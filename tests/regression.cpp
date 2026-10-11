#include "stdafx.h"

#include <atomic>
#include <chrono>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <thread>

#include "CEFile.h"
#include "CEHTTPReader.h"
#include "CEHelper.h"
#include "CERichEditMemoryStorage.h"
#include "action_copy.h"
#include "action_pause.h"
#include "event_time.h"
#include "schedule.h"
#include "size_utils.h"

namespace {
CWinApp app;

void Check(bool condition, const char* message) {
  if (!condition) {
    throw std::runtime_error(message);
  }
}

class TestEntry : public Entry {
 public:

  explicit TestEntry(int value) : value(value) {
    ++live_count;
  }

  ~TestEntry() override {
    --live_count;
  }

  BOOL GetListDispInfo(LVITEM*) override {
    return FALSE;
  }

  int GetImage() override {
    return 0;
  }

  BOOL Edit(DWORD) override {
    return FALSE;
  }

  Entry* GetNewCopy() override {
    if (fail_copy) {
      throw std::runtime_error("injected clone failure");
    }
    return new TestEntry(value);
  }

  int value;
  bool fail_copy = false;
  static int live_count;
};

int TestEntry::live_count = 0;

class TestContainer : public AbstractContainer {
 public:

  Entry* GetNew(TYPE_ENTRY) override {
    return new TestEntry(0);
  }

  void SetColumnsWidth(LPELISTCTRL, int) override {
  }

  void EraseFirst() {
    entries.erase(entries.begin());
  }
};

class ThrowingAction : public ActionPause {
 public:

  BOOL StartAction(const Job*) override {
    throw std::runtime_error("injected worker failure");
  }

  Entry* GetNewCopy() override {
    return new ThrowingAction;
  }
};

std::atomic<bool> shutdown_action_started(false);
std::atomic<bool> shutdown_action_finished(false);
std::atomic<bool> shutdown_core_available(false);

class ShutdownAction : public ActionPause {
 public:

  BOOL StartAction(const Job*) override {
    shutdown_action_started = true;
    Sleep(100);
    shutdown_core_available = Core() != nullptr;
    if (Core()) {
      Core()->GetMessages()->AddMessage(L"shutdown completion");
    }
    shutdown_action_finished = true;
    return TRUE;
  }

  Entry* GetNewCopy() override {
    return new ShutdownAction;
  }
};

void TestCoreShutdown() {
  Schedule schedule;
  schedule.SetAlias(L"core shutdown regression");
  schedule.GetActions()->AddEntry(new ShutdownAction);
  Core()->GetJobs()->StartNew(&schedule);
  const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
  while (!shutdown_action_started && std::chrono::steady_clock::now() < deadline) {
    Sleep(1);
  }
  Check(shutdown_action_started, "shutdown worker did not start");
  DeleteCore();
  Check(shutdown_action_finished && shutdown_core_available, "Core destroyed before worker completion");
  Check(Core() == nullptr, "Core observer not cleared after shutdown");
  DeleteCore();
  std::cout << "Core remains available until active workers finish; repeated deletion passed\n";
}

void TestOwnership() {
  {
    TestContainer source;
    source.AddEntry(new TestEntry(1));
    source.AddEntry(new TestEntry(2));
    Entry* first = source.GetFirstEntry();
    TestContainer copy(source);
    Check(copy.GetEntry(0) != first && TestEntry::live_count == 4, "deep-copy ownership");
    Check(source.GetNextEntry() == source.GetEntry(1), "copy changed source iterator");
    copy = copy;
    Check(copy.GetEntriesCount() == 2 && TestEntry::live_count == 4, "self-assignment destroyed entries");
    static_cast<TestEntry*>(source.GetEntry(1))->fail_copy = true;
    bool copy_failed = false;
    try {
      copy = source;
    } catch (const std::runtime_error&) {
      copy_failed = true;
    }
    Check(copy_failed, "clone failure not propagated");
    Check(copy.GetEntriesCount() == 2 && TestEntry::live_count == 4, "failed copy lost entries or leaked");
    source.GetFirstEntry();
    source.EraseFirst();
    source.GetBackIterator();
    Check(source.GetNextEntry() == source.GetEntry(0), "deleting first entry skipped successor");
    Check(source.GetNextEntry() == nullptr, "iterator passed end");
    Check(source.SearchBy(copy.GetEntry(0)) == -1, "observer from another owner matched");
    copy.DeleteAll();
    Check(copy.GetFirstEntry() == nullptr && TestEntry::live_count == 1, "clear ownership");
  }
  Check(TestEntry::live_count == 0, "container destructor leaked entries");
  std::cout << "ownership, copying, exception cleanup and deletion iteration passed\n";
}

void WriteLanguage(const wchar_t* path, const std::wstring& contents) {
  std::ofstream output(path, std::ios::binary);
  output.write(reinterpret_cast<const char*>(contents.data()), static_cast<std::streamsize>(contents.size() * sizeof(wchar_t)));
  Check(output.good(), "language fixture write");
}

void TestLanguage() {
  const wchar_t* path = L"..\\..\\tests\\lookup.language";
  WriteLanguage(path,
                L"\xFEFF"
                L"Test\r\n01 02: second\r\n01 01: first\r\n01 01: duplicate\r\n02 00: other\r\n");
  Language language(path);
  Check(language.LoadLanguage() != FALSE, "load language fixture");
  CString text;
  Check(language.GetString(1, 1, &text) && text == L"first", "first duplicate ID must win");
  Check(!language.GetString(0xFF, 0xFF, &text), "missing ID lookup");
  std::vector<CString> group;
  Check(language.GetArray(1, nullptr, &group) == 3 && group[0] == L"second" && group[1] == L"first", "menu/file order changed");
  language.UnloadLanguage();
  Check(!language.GetString(1, 1, &text), "unloaded index stayed live");
  WriteLanguage(path,
                L"\xFEFF"
                L"Test\r\n01 01: replacement\r\n01 02: b\r\n01 03: c\r\n01 04: d\r\n");
  Check(language.LoadLanguage() && language.GetString(1, 1, &text) && text == L"replacement", "reload index stayed stale");
  {
    std::ofstream output(path, std::ios::binary | std::ios::app);
    output.put('x');
  }
  language.UnloadLanguage();
  Check(!language.LoadLanguage(), "odd UTF-16 file length accepted");
  std::cout << "language duplicates, ordering, missing IDs, reload and truncation passed\n";
}

void TestStreams() {
  BYTE input[] = {1, 2, 3, 4};
  BYTE output[4] = {};
  LONG written = 0;
  CERichEditMemoryStorage reader(input, 4);
  Check(reader.dwCookie == reinterpret_cast<DWORD_PTR>(&reader), "stream cookie lost high pointer bits");
  Check(reader.pfnCallback(reader.dwCookie, output, 2, &written) == 0 && written == 2 && output[1] == 2, "partial stream read");
  Check(reader.pfnCallback(reader.dwCookie, output + 2, 2, &written) == 0 && output[3] == 4, "second stream read");
  Check(reader.pfnCallback(reader.dwCookie, output, 2, &written) == 0 && written == 0, "stream EOF");
  Check(reader.pfnCallback(reader.dwCookie, output, -1, &written) == ERROR_INVALID_PARAMETER, "negative stream size");
  reader.SetCopiedSize(5);
  Check(reader.pfnCallback(reader.dwCookie, output, 1, &written) == ERROR_INVALID_DATA, "invalid read offset");
  CERichEditMemoryStorage writer(nullptr, 0, CERichEditMemoryStorage::enModeStreamOut);
  for (int i = 0; i < 100; ++i) {
    Check(writer.pfnCallback(writer.dwCookie, input, 4, &written) == 0 && written == 4, "stream append");
  }
  Check(writer.GetBufferSize() == 400 && writer.GetBuffer()[399] == 4, "stream reallocation lost content");
  writer.SetBufferSize(MAXDWORD);
  Check(writer.pfnCallback(writer.dwCookie, input, 4, &written) == ERROR_BUFFER_OVERFLOW && written == 0, "stream overflow");
  writer.ClearBuffer();
  Check(writer.GetBufferSize() == 0 && writer.GetBuffer() == nullptr, "stream clear");
  CEHTTPReader http;
  http.AllocateBuffer(6);
  Check(http.GetBufferSize() == 6 && http.GetBuffer()[6] == 0, "HTTP terminator reserve");
  http.AllocateBuffer(12);
  Check(http.GetBufferSize() == 12 && http.GetBuffer()[11] == 0, "HTTP reallocation");
  http.FreeBuffer();
  Check(http.GetBuffer() == nullptr && http.GetBufferSize() == 0, "HTTP clear");
  std::cout << "x64 stream cookies, buffer lifetime, EOF and overflow passed\n";
}

void TestJobsAndMessages() {
  Core()->GetSystemSet()->beepOnErrors = FALSE;
  Core()->GetSystemSet()->entriesInLog = 2;
  MessagesContainer messages;
  messages.AddMessage(L"first");
  messages.AddMessage(L"second");
  messages.AddMessage(L"third");
  {
    std::lock_guard<std::recursive_mutex> lock(*messages.GetCriticalSection());
    messages.CleanUp(nullptr);
  }
  Check(messages.GetEntriesCount() == 2 && CString(messages.GetEntry(0)->GetDescription()) == L"second", "log prefix trim");
  Core()->GetSystemSet()->entriesInLog = -1;
  messages.CleanUp(nullptr);
  Check(messages.GetEntriesCount() == 0, "negative log limit");
  Schedule schedule;
  schedule.SetAlias(L"regression worker");
  auto* pause = new ActionPause;
  pause->SetPause(10);
  schedule.GetActions()->AddEntry(pause);
  {
    JobsContainer jobs;
    for (int i = 0; i < 8; ++i) {
      jobs.StartNew(&schedule);
    }
    jobs.WaitForAll();
    jobs.FreeMemory();
    Check(jobs.GetSize() == 0, "completed jobs not reclaimed");
    jobs.StartNew(&schedule);
    // Destructor must join this worker before its copied actions are destroyed.
  }
  schedule.GetActions()->DeleteAll();
  schedule.GetActions()->AddEntry(new ThrowingAction);
  JobsContainer failed_jobs;
  failed_jobs.StartNew(&schedule);
  failed_jobs.WaitForAll();
  failed_jobs.FreeMemory();
  Check(failed_jobs.GetSize() == 0, "throwing worker remained active");
  MessagesContainer* log = Core()->GetMessages();
  Check(CString(log->GetEntry(log->GetEntriesCount() - 1)->GetDescription()) == L"Backup worker failed", "worker failure missing from log");
  std::cout << "recursive message locking, log trim and worker shutdown passed\n";
}

class ProgressAction : public ActionCopy {
 public:

  BOOL StartAction(const Job*) override {
    Sleep(50);
    FILETIME now;
    GetSystemTimeAsFileTime(&now);
    CalculateFullBackup(&now);
    UpdateValues(&now);
    return TRUE;
  }

  Entry* GetNewCopy() override {
    ProgressAction* copy = new ProgressAction;
    copy->ActionCopy::operator=(*this);
    return copy;
  }
};

void TestBackupProgress() {
  AdvancedFilter source;
  source.SetOptionCopyFullSourceEveryValue(MAXDWORD);
  source.SetOptionCopyFullSourceEveryType(enTYPE_BACKUPS_COUNT);
  FILETIME time = {10, 1};
  source.SetTimeOfLastBackup(&time);
  AdvancedFilter independent(source);
  independent = independent;
  independent.UpdateValues(&time);
  Check(source.GetBackupsSinceFullSource() == 0 && independent.GetBackupsSinceFullSource() == 1, "ordinary copy published progress");
  Check(independent.GetTimeOfLastBackup().dwLowDateTime == 10, "copy/self-assignment lost progress");

  AdvancedFilter older_job(source);
  AdvancedFilter newer_job(source);
  older_job.BindJobProgress(source);
  newer_job.BindJobProgress(source);
  FILETIME newer_time = {20, 1};
  newer_job.UpdateValues(&newer_time);
  older_job.UpdateValues(&time);
  Check(source.GetTimeOfLastBackup().dwLowDateTime == 20 && source.GetBackupsSinceFullSource() == 1,
        "older overlapping job rewound progress");

  AdvancedFilter detached;
  {
    AdvancedFilter temporary;
    detached = temporary;
    detached.BindJobProgress(temporary);
  }
  detached.UpdateValues(&newer_time);
  Check(detached.GetTimeOfLastBackup().dwLowDateTime == 20, "completion after source deletion lost local progress");

  AdvancedFilter concurrent_job(source);
  concurrent_job.BindJobProgress(source);
  std::thread updater([&concurrent_job]() {
    for (DWORD i = 21; i < 2021; ++i) {
      FILETIME next = {i, 1};
      concurrent_job.UpdateValues(&next);
    }
  });
  for (int i = 0; i < 2000; ++i) {
    picojson::object saved;
    source.Save(saved);
    AdvancedFilter snapshot(source);
    Check(snapshot.GetTimeOfLastBackup().dwHighDateTime == 1, "concurrent progress snapshot corrupted");
  }
  updater.join();
  Check(source.GetBackupsSinceFullSource() == 2001, "concurrent completion lost counts");

  Schedule schedule;
  ProgressAction* action = new ProgressAction;
  action->SetOptionCopyFullSourceEveryValue(MAXDWORD);
  action->SetOptionCopyFullSourceEveryType(enTYPE_BACKUPS_COUNT);
  action->SetOptionOnlyNewAndModified(TRUE);
  FILETIME baseline;
  GetSystemTimeAsFileTime(&baseline);
  action->CalculateFullBackup(&baseline);
  action->UpdateValues(&baseline);
  schedule.GetActions()->AddEntry(action);
  JobsContainer jobs;
  jobs.StartNew(&schedule);
  jobs.WaitForAll();
  Check(action->GetBackupsSinceFullSource() == 1, "Job did not bind originating progress");
  jobs.StartNew(&schedule);
  schedule.GetActions()->DeleteAll();
  jobs.WaitForAll();
  std::cout << "independent copies, deleted source, job binding and synchronized monotonic progress passed\n";
}

FILETIME BackupTime(uint64_t value) {
  FILETIME time = {static_cast<DWORD>(value), static_cast<DWORD>(value >> 32)};
  return time;
}

uint64_t BackupTicks(const FILETIME& time) {
  return (uint64_t(time.dwHighDateTime) << 32) | time.dwLowDateTime;
}

CompactTime CalendarTime(WORD year, WORD month, WORD day, WORD hour, WORD minute) {
  SYSTEMTIME calendar = {};
  calendar.wYear = year;
  calendar.wMonth = month;
  calendar.wDay = day;
  calendar.wHour = hour;
  calendar.wMinute = minute;
  FILETIME time;
  Check(SystemTimeToFileTime(&calendar, &time) && FileTimeToSystemTime(&time, &calendar), "calendar fixture invalid");
  return CompactTime(calendar);
}

void TestCalendarAndEvents() {
  for (WORD hour = 0; hour < 24; ++hour) {
    const CompactTime calendar = CalendarTime(2026, 10, 12, hour, 59);
    Check(calendar.GetHour() == hour && calendar.GetMinute() == 59 && calendar.GetDayOfWeek() == 1, "hour/weekday packing");
    CompactTime restored(0);
    Check(restored.SetFromMinutes(calendar.GetInMinutes()) && restored == calendar, "calendar minutes round trip");
    EventTime event;
    event.SetActivationTime(calendar);
    picojson::object saved;
    event.Save(saved);
    EventTime loaded;
    Check(loaded.Load(saved) && loaded.GetActivationTime() == calendar, "saved event hour changed");
    EVENT_DATA data;
    data.time = calendar;
    EVENT_RESULT result;
    Check(loaded.Check(data, result) && !loaded.Check(data, result), "one-shot event duplicate/omitted");
  }
  const CompactTime maximum = CalendarTime(2993, 12, 31, 23, 59);
  CompactTime restored(0);
  Check(restored.SetFromMinutes(maximum.GetInMinutes()) && restored == maximum, "maximum calendar year packing");
  const CompactTime leap = CalendarTime(2028, 2, 29, 23, 59);
  Check(restored.SetFromMinutes(leap.GetInMinutes()) && restored == leap, "leap date round trip");
  Check(!restored.SetFromMinutes((std::numeric_limits<uint64_t>::max)()) && restored.IsEmpty(), "minute overflow accepted");
  SYSTEMTIME converted;
  const CompactTime future = CalendarTime(2040, 6, 1, 23, 59);
  TimeUtils::UnixTimeToSystemTime(static_cast<__time64_t>(future.GetInMinutes() * 60), &converted);
  Check(CompactTime(converted) == future, "post-2038 Unix conversion truncated");
  const SYSTEMTIME pre_epoch = {1969, 12, 3, 31, 23, 59, 0, 0};
  Check(TimeUtils::SystemTimeToUnixTime(pre_epoch) == 0, "pre-epoch Unix conversion underflow");

  EventTime periodic;
  const CompactTime start = CalendarTime(2026, 10, 12, 13, 15);
  periodic.SetActivationTime(start);
  periodic.SetSelectedPeriodicity(PERIODICITY::MINUTES);
  periodic.SetPeriodicityValue(60);
  EVENT_DATA data;
  EVENT_RESULT result;
  data.time = CalendarTime(2026, 10, 12, 12, 15);
  Check(!periodic.Check(data, result), "future event fired before its start");
  data.time = CalendarTime(2026, 10, 12, 14, 14);
  Check(!periodic.Check(data, result), "periodic event fired between intervals");
  data.time = CalendarTime(2026, 10, 12, 14, 15);
  Check(periodic.Check(data, result), "periodic event missing at boundary");
  periodic.SetPeriodicityValue(0);
  data.time = start;
  Check(!periodic.Check(data, result), "zero periodic interval accepted");
  picojson::object saved;
  periodic.Save(saved);
  EventTime invalid;
  Check(!invalid.Load(saved), "zero periodic interval loaded");
  saved["periodicity_value"] = picojson::value(int64_t(-1));
  Check(!invalid.Load(saved), "negative periodic interval loaded");
  saved["periodicity_value"] = picojson::value(int64_t(MAXDWORD) + 1);
  Check(!invalid.Load(saved), "overflowing periodic interval loaded");
  saved["periodicity_value"] = picojson::value(int64_t(1));
  saved["periodicity_selected"] = picojson::value(int64_t(256));
  Check(!invalid.Load(saved), "invalid periodic enum wrapped on load");
  saved["periodicity_selected"] = picojson::value(int64_t(PERIODICITY::DAYS));
  saved["periodicity_value"] = picojson::value(int64_t(MAXDWORD));
  Check(invalid.Load(saved), "valid large periodic interval rejected");
  data.time = CalendarTime(2026, 10, 13, 13, 15);
  Check(!invalid.Check(data, result), "large day interval multiplication overflowed");
  saved["event_activation_time"] = picojson::value((std::numeric_limits<int64_t>::max)());
  Check(!invalid.Load(saved), "unrepresentable activation date loaded");
  periodic.SetSelectedPeriodicity(PERIODICITY::YEARS);
  periodic.SetPeriodicityValue(1);
  data.time = CalendarTime(2025, 10, 12, 13, 15);
  Check(!periodic.Check(data, result), "yearly event fired before start");
  data.time = CalendarTime(2027, 10, 12, 13, 15);
  Check(periodic.Check(data, result), "yearly event missing");
  std::cout << "all hours, calendar persistence, post-2038 conversion and periodic validation passed\n";
}

void TestFullBackupIntervals() {
  FILETIME start;
  const SYSTEMTIME calendar = CalendarTime(2026, 10, 12, 12, 0).ToSystemTime();
  Check(SystemTimeToFileTime(&calendar, &start), "backup date fixture");
  AdvancedFilter filter;
  filter.SetOptionOnlyNewAndModified(TRUE);
  filter.SetOptionCopyFullSourceEveryValue(60);
  filter.SetOptionCopyFullSourceEveryType(enTYPE_BACKUPS_MINUTES);
  filter.CalculateFullBackup(&start);
  Check(filter.DoFullBackup(), "first backup not full");
  filter.UpdateValues(&start);
  picojson::object saved;
  filter.Save(saved);
  Check(static_cast<uint64_t>(picojson::getInt64(saved, "time_of_last_backup", 0)) == BackupTicks(start),
        "FILETIME serialization lost bits");
  AdvancedFilter restored;
  Check(restored.Load(saved) && BackupTicks(restored.GetTimeOfLastBackup()) == BackupTicks(start), "FILETIME reload lost bits");
  FILETIME half = BackupTime(BackupTicks(start) + 30 * 60 * 10000000ULL);
  restored.CalculateFullBackup(&half);
  Check(!restored.DoFullBackup(), "full backup before interval");
  restored.UpdateValues(&half);
  FILETIME boundary = BackupTime(BackupTicks(start) + 60 * 60 * 10000000ULL);
  restored.CalculateFullBackup(&boundary);
  Check(restored.DoFullBackup(), "incremental backup postponed full interval");
  restored.UpdateValues(&boundary);
  restored.Save(saved);
  Check(static_cast<uint64_t>(picojson::getInt64(saved, "time_of_last_full_backup", 0)) == BackupTicks(boundary),
        "last full timestamp not saved");

  const DWORD types[] = {enTYPE_BACKUPS_MINUTES, enTYPE_BACKUPS_HOURS, enTYPE_BACKUPS_DAYS};
  const uint64_t seconds[] = {60, 3600, 86400};
  for (int i = 0; i < 3; ++i) {
    Check(restored.Load(saved), "interval fixture reload");
    restored.SetOptionCopyFullSourceEveryValue(1);
    restored.SetOptionCopyFullSourceEveryType(types[i]);
    FILETIME before = BackupTime(BackupTicks(boundary) + seconds[i] * 10000000ULL - 1);
    restored.CalculateFullBackup(&before);
    Check(!restored.DoFullBackup(), "full backup before unit boundary");
    FILETIME at = BackupTime(BackupTicks(boundary) + seconds[i] * 10000000ULL);
    restored.CalculateFullBackup(&at);
    Check(restored.DoFullBackup(), "full backup missing at unit boundary");
    restored.SetOptionCopyFullSourceEveryValue(MAXDWORD);
    restored.CalculateFullBackup(&at);
    Check(!restored.DoFullBackup(), "large full interval overflowed");
    restored.CalculateFullBackup(&start);
    Check(!restored.DoFullBackup(), "clock rollback triggered full backup");
  }
  Check(restored.Load(saved), "count fixture reload");
  restored.SetOptionCopyFullSourceEveryValue(2);
  restored.SetOptionCopyFullSourceEveryType(enTYPE_BACKUPS_COUNT);
  for (int i = 1; i <= 3; ++i) {
    FILETIME next = BackupTime(BackupTicks(boundary) + uint64_t(i) * 10000000ULL);
    restored.CalculateFullBackup(&next);
    Check((restored.DoFullBackup() != FALSE) == (i == 3), "count full backup boundary");
    restored.UpdateValues(&next);
  }
  Check(restored.GetBackupsSinceFullSource() == 0, "full backup did not reset count");
  saved.erase("time_of_last_full_backup");
  Check(restored.Load(saved), "legacy backup JSON rejected");
  restored.CalculateFullBackup(&boundary);
  Check(restored.DoFullBackup(), "legacy file did not establish full baseline");
  saved["time_of_last_backup"] = picojson::value(int64_t(1));
  Check(restored.Load(saved) && BackupTicks(restored.GetTimeOfLastBackup()) == 0, "logical OR legacy timestamp not cleared");
  restored.CalculateFullBackup(&boundary);
  Check(restored.DoFullBackup(), "corrupted legacy time did not request full backup");
  saved["copy_full_source_every_value"] = picojson::value(int64_t(-1));
  Check(!restored.Load(saved), "negative full interval loaded");
  std::cout << "FILETIME persistence, full backup time/count boundaries and legacy baseline migration passed\n";
}

void TestWindowsUtilities() {
  Check(size_utils::CheckedSize<int>(0) == 0, "zero size conversion");
  const size_t maximum = static_cast<size_t>((std::numeric_limits<int>::max)());
  Check(size_utils::CheckedSize<int>(maximum) == (std::numeric_limits<int>::max)(), "maximum int conversion");
  bool rejected = false;
  try {
    size_utils::CheckedSize<int>(maximum + 1);
  } catch (const std::overflow_error&) {
    rejected = true;
  }
  Check(rejected, "overflowing int conversion accepted");
  Check(size_utils::CheckedSize<DWORD>(MAXDWORD) == MAXDWORD, "maximum DWORD conversion");
  rejected = false;
  try {
    size_utils::CheckedSize<DWORD>(static_cast<size_t>(MAXDWORD) + 1);
  } catch (const std::overflow_error&) {
    rejected = true;
  }
  Check(rejected, "overflowing DWORD conversion accepted");
  SYSTEMTIME time = {};
  time.wYear = 2026;
  time.wMonth = 10;
  time.wDay = 12;
  time.wHour = 13;
  time.wMinute = 14;
  time.wSecond = 15;
  CString text;
  CEHelper::GetTimeDateFormat(&time, L"HH':'mm':'ss", L"yyyy'-'MM'-'dd", &text, LOCALE_SSHORTDATE, FALSE);
  Check(text == L"2026-10-12 13:14:15", "explicit date/time formatting");
  text.Empty();
  CEHelper::GetTimeDateFormat(&time, nullptr, nullptr, &text, LOCALE_SSHORTDATE, TRUE);
  Check(!text.IsEmpty(), "locale date/time formatting");
  Check(CEHelper::ASCIItoUNICODE("sample") == L"sample", "ANSI conversion");
  Check(CEHelper::ASCIItoUNICODE(nullptr).IsEmpty(), "null ANSI conversion");
  {
    std::ofstream source("../../tests/source copy.txt", std::ios::binary);
    source << "shell copy fixture";
    Check(source.good(), "shell fixture write");
  }
  Check(CEFile::ShellCopy(L"..\\..\\tests\\source copy.txt", L"..\\..\\tests\\destination copy.txt") != FALSE, "shell copy with spaces");
  std::ifstream copied("../../tests/destination copy.txt", std::ios::binary);
  std::string contents((std::istreambuf_iterator<char>(copied)), std::istreambuf_iterator<char>());
  Check(contents == "shell copy fixture", "shell copied contents");
  std::cout << "checked sizes, locale utilities and shell copy passed\n";
}

void BenchmarkLookup() {
  const wchar_t* path = L"..\\..\\tests\\benchmark.language";
  std::wstring contents =
      L"\xFEFF"
      L"Benchmark\r\n";
  std::vector<std::unique_ptr<std::pair<WORD, CString>>> reference;
  for (unsigned int i = 0; i < 1000; ++i) {
    wchar_t line[64];
    swprintf_s(line, L"%02X %02X: item%u\r\n", i >> 8, i & 0xFF, i);
    contents += line;
    wchar_t text[32];
    swprintf_s(text, L"item%u", i);
    reference.push_back(std::unique_ptr<std::pair<WORD, CString>>(new std::pair<WORD, CString>(static_cast<WORD>(i), CString(text))));
  }
  WriteLanguage(path, contents);
  Language language(path);
  Check(language.LoadLanguage() != FALSE, "benchmark fixture");
  const int repetitions = 100000;
  volatile size_t consumed = 0;
  auto start = std::chrono::steady_clock::now();
  for (int i = 0; i < repetitions; ++i) {
    WORD key = static_cast<WORD>(i % reference.size());
    for (const auto& entry : reference) {
      if (entry->first == key) {
        CString result = entry->second;
        consumed += result.GetLength();
        break;
      }
    }
  }
  auto linear = std::chrono::steady_clock::now() - start;
  start = std::chrono::steady_clock::now();
  for (int i = 0; i < repetitions; ++i) {
    WORD key = static_cast<WORD>(i % reference.size());
    CString result;
    Check(language.GetString(static_cast<BYTE>(key >> 8), static_cast<BYTE>(key), &result) != FALSE, "benchmark lookup");
    consumed += result.GetLength();
  }
  auto indexed = std::chrono::steady_clock::now() - start;
  std::cout << "lookup benchmark (1000 entries, 100000 lookups): linear "
            << std::chrono::duration_cast<std::chrono::milliseconds>(linear).count() << " ms, indexed "
            << std::chrono::duration_cast<std::chrono::milliseconds>(indexed).count() << " ms\n";
}
}  // namespace

int main() {
  if (!AfxWinInit(GetModuleHandle(nullptr), nullptr, GetCommandLine(), 0)) {
    return 1;
  }
  InitCommonControls();
  // Keep any MFC profile reads/writes inside the disposable fixture directory.
  free(const_cast<wchar_t*>(app.m_pszProfileName));
  app.m_pszProfileName = _wcsdup(L"..\\..\\tests\\profile.ini");
  try {
    NewCore();
    Check(Core()->GetLanguage()->GetLanguagesList() != FALSE, "language resources missing");
    Check(Core()->GetLanguage()->ActivateLanguage(L"English") != FALSE, "English language activation");
    TestOwnership();
    TestLanguage();
    TestStreams();
    TestJobsAndMessages();
    TestBackupProgress();
    TestCalendarAndEvents();
    TestFullBackupIntervals();
    TestWindowsUtilities();
    BenchmarkLookup();
    TestCoreShutdown();
    std::cout << "all regression groups passed\n";
    return 0;
  } catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    if (Core() != nullptr) {
      DeleteCore();
    }
    return 1;
  }
}
