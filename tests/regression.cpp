#include "stdafx.h"

#include <psapi.h>
#include <winioctl.h>

#include <atomic>
#include <chrono>
#include <fstream>
#include <functional>
#include <iostream>
#include <stdexcept>
#include <thread>

#include "7zip/7zip/Archive/IArchive.h"
#include "7zip/Common/MyCom.h"
#include "CEFile.h"
#include "CEHTTPReader.h"
#include "CEHelper.h"
#include "CERichEditMemoryStorage.h"
#include "CEUpdaterService.h"
#include "action_7zip.h"
#include "action_copy.h"
#include "action_copy_dialog.h"
#include "action_delete.h"
#include "action_execute.h"
#include "action_pause.h"
#include "action_power.h"
#include "action_sync.h"
#include "action_sync_dialog.h"
#include "action_tests.h"
#include "application_tests.h"
#include "editor_tests.h"
#include "event_tests.h"
#include "event_time.h"
#include "event_time_dialog.h"
#include "folder_custom.h"
#include "folder_tests.h"
#include "item_file.h"
#include "items_container.h"
#include "schedule.h"
#include "schedule_dialog.h"
#include "scheduling_tests.h"
#include "service_client_tests.h"
#include "service_tests.h"
#include "size_utils.h"
#include "test_support.h"

namespace {
class RegressionApp : public CWinApp {
 public:

  int DoMessageBox(LPCTSTR prompt, UINT type, UINT prompt_id) override {
    if (auto* capture = test_support::ValidationMessages::Current()) {
      capture->texts_.emplace_back(prompt);
      return IDOK;
    }
    return CWinApp::DoMessageBox(prompt, type, prompt_id);
  }
};

RegressionApp app;

void Check(bool condition, const char* message) {
  if (!condition) {
    throw std::runtime_error(message);
  }
}

class TestEntry : public Entry {
 public:

  explicit TestEntry(int value) : value_(value) {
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
    if (fail_copy_) {
      throw std::runtime_error("injected clone failure");
    }
    return new TestEntry(value_);
  }

  int value_;
  bool fail_copy_ = false;
  static int live_count;
};

int TestEntry::live_count = 0;

class TestContainer : public AbstractContainer {
 public:

  Entry* GetNew(EntryType) override {
    return new TestEntry(0);
  }

  void SetColumnsWidth(CEListCtrlPointer, int) override {
  }

  void EraseFirst() {
    entries_.erase(entries_.begin());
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
    static_cast<TestEntry*>(source.GetEntry(1))->fail_copy_ = true;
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
  Check(language.GetString(LNG_QUESTION_DELETE, &text) && text == L"first", "first duplicate ID must win");
  Check(!language.GetString(LNG_INVALID_KEY, &text), "missing ID lookup");
  std::vector<CString> group;
  Check(language.GetArray(LNG_GROUP_QUESTION, nullptr, &group) == 3 && group[0] == L"second" && group[1] == L"first",
        "menu/file order changed");
  language.UnloadLanguage();
  Check(!language.GetString(LNG_QUESTION_DELETE, &text), "unloaded index stayed live");
  WriteLanguage(path,
                L"\xFEFF"
                L"Test\r\n01 01: replacement\r\n01 02: b\r\n01 03: c\r\n01 04: d\r\n");
  Check(language.LoadLanguage() && language.GetString(LNG_QUESTION_DELETE, &text) && text == L"replacement", "reload index stayed stale");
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
  Core()->GetSystemSet()->beep_on_errors_ = FALSE;
  Core()->GetSystemSet()->entries_in_log_ = 2;
  MessagesContainer messages;
  messages.AddMessage(L"first");
  messages.AddMessage(L"second");
  messages.AddMessage(L"third");
  {
    std::lock_guard<std::recursive_mutex> lock(*messages.GetCriticalSection());
    messages.CleanUp(nullptr);
  }
  Check(messages.GetEntriesCount() == 2 && CString(messages.GetEntry(0)->GetDescription()) == L"second", "log prefix trim");
  Core()->GetSystemSet()->entries_in_log_ = -1;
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
    EventData data;
    data.time = calendar;
    EventResult result;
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
  periodic.SetSelectedPeriodicity(Periodicity::MINUTES);
  periodic.SetPeriodicityValue(60);
  EventData data;
  EventResult result;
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
  saved["periodicity_selected"] = picojson::value(int64_t(Periodicity::DAYS));
  saved["periodicity_value"] = picojson::value(int64_t(MAXDWORD));
  Check(invalid.Load(saved), "valid large periodic interval rejected");
  data.time = CalendarTime(2026, 10, 13, 13, 15);
  Check(!invalid.Check(data, result), "large day interval multiplication overflowed");
  saved["event_activation_time"] = picojson::value((std::numeric_limits<int64_t>::max)());
  Check(!invalid.Load(saved), "unrepresentable activation date loaded");
  periodic.SetSelectedPeriodicity(Periodicity::YEARS);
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

void WriteFixture(const std::wstring& path, const std::string& contents) {
  std::ofstream stream(path.c_str(), std::ios::binary | std::ios::trunc);
  stream.write(contents.data(), static_cast<std::streamsize>(contents.size()));
  Check(stream.good(), "fixture write failed");
}

std::string ReadFixture(const std::wstring& path) {
  std::ifstream stream(path.c_str(), std::ios::binary);
  Check(stream.good(), "fixture read failed");
  return std::string(std::istreambuf_iterator<char>(stream), std::istreambuf_iterator<char>());
}

std::wstring FixtureDirectory(const wchar_t* name) {
  wchar_t full[MAX_PATH];
  const std::wstring relative = std::wstring(L"..\\..\\tests\\") + name;
  const DWORD length = GetFullPathName(relative.c_str(), MAX_PATH, full, nullptr);
  Check(length != 0 && length < MAX_PATH, "fixture path resolution");
  Check(CreateDirectory(full, nullptr) || GetLastError() == ERROR_ALREADY_EXISTS, "fixture directory creation");
  return full;
}

class FailedSaveAction : public ActionPause {
 public:

  bool Save(picojson::object&) override {
    return false;
  }
};

void TestPersistence() {
  const std::wstring directory = FixtureDirectory(L"persistence");
  const std::wstring path = directory + L"\\schedules.json";
  const CString old_directory = Core()->GetRunTimeSet()->user_data_folder_;
  Core()->GetRunTimeSet()->user_data_folder_ = directory.c_str();
  SchedulesContainer schedules;
  Schedule* schedule = new Schedule;
  schedule->SetAlias(L"backup \u0414\u0430\u043d\u043d\u044b\u0435 \u65e5\u672c\u8a9e");
  schedule->GetActions()->AddEntry(new ActionCopy);
  EventTime* event = new EventTime;
  event->SetActivationTime(CalendarTime(2026, 10, 12, 23, 59));
  schedule->GetEvents()->AddEntry(event);
  schedules.AddEntry(schedule);
  Check(Core()->SerializeContainer(L"schedules", &schedules, TRUE), "initial atomic save");
  const std::string valid = ReadFixture(path);
  SchedulesContainer loaded;
  Check(Core()->SerializeContainer(L"schedules", &loaded, FALSE) && loaded.GetEntriesCount() == 1, "saved schedules reload");
  Check(CString(loaded.GetEntry(0)->GetAlias()) == schedule->GetAlias(), "Unicode persistence round trip");
  schedule->SetAlias(L"replacement");
  Check(Core()->SerializeContainer(L"schedules", &schedules, TRUE) && ReadFixture(path) != valid, "atomic replacement unchanged");
  WriteFixture(path, valid);
  const HANDLE locked = CreateFile(path.c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
  Check(locked != INVALID_HANDLE_VALUE, "locked target fixture");
  const BOOL lock_save = Core()->SerializeContainer(L"schedules", &schedules, TRUE);
  const BOOL lock_load = Core()->SerializeContainer(L"schedules", &loaded, FALSE);
  CloseHandle(locked);
  Check(!lock_save && !lock_load && ReadFixture(path) == valid, "locked target was accepted/modified");
  Check(!Core()->SerializeContainer(L"schedules", &schedules, TRUE), "save after unreadable load was not blocked");
  Check(Core()->SerializeContainer(L"schedules", &loaded, FALSE), "successful reload did not recover");
  Check(SetFileAttributes(path.c_str(), FILE_ATTRIBUTE_READONLY), "readonly fixture");
  const BOOL readonly_save = Core()->SerializeContainer(L"schedules", &schedules, TRUE);
  SetFileAttributes(path.c_str(), FILE_ATTRIBUTE_NORMAL);
  Check(!readonly_save && ReadFixture(path) == valid, "failed replacement destroyed original");
  schedule->GetActions()->AddEntry(new FailedSaveAction);
  Check(!Core()->SerializeContainer(L"schedules", &schedules, TRUE) && ReadFixture(path) == valid,
        "nested serialization failure overwrote original");

  const std::string invalid_files[] = {
      "",
      "{",
      valid.substr(0, valid.size() / 2),
      "[]",
      "{}",
      "{\"schedules\":{}}",
      "{\"schedules\":[42]}",
      "{\"schedules\":[{\"type\":999}]}",
      "{\"schedules\":[{\"type\":4294967299}]}",
      "{\"schedules\":[{\"type\":\"3\"}]}",
      "{\"schedules\":[{\"type\":3,\"actions\":[],\"events\":[],\"active\":\"yes\"}]}",
      "{\"schedules\":[{\"type\":3,\"actions\":[],\"events\":[]},{\"type\":3,\"actions\":42,\"events\":[]}]}",
      "{\"schedules\":[{\"type\":3,\"actions\":[{\"type\":17,\"source_folders\":[],\"destination_folders\":[],\"only_new_and_modified\":"
      "\"yes\"}],\"events\":[]}]}",
      "{\"schedules\":[{\"type\":3,\"actions\":[{\"type\":38,\"milliseconds\":4294967296}],\"events\":[]}]}",
      "{\"schedules\":[{\"type\":3,\"actions\":[],\"events\":[],\"alias\":\"bad\\u0000path\"}]}",
      "{\"schedules\":[{\"type\":3,\"actions\":[],\"events\":[],\"alias\":\"\xFF\"}]}",
      valid + "garbage",
      std::string(65, '[') + "0" + std::string(65, ']')};
  Entry* original = loaded.GetEntry(0);
  for (const auto& invalid : invalid_files) {
    WriteFixture(path, invalid);
    Check(!Core()->SerializeContainer(L"schedules", &loaded, FALSE), "corrupt/schema-invalid JSON accepted");
    Check(loaded.GetEntriesCount() == 1 && loaded.GetEntry(0) == original, "failed load published partial/default entries");
    Check(!Core()->SerializeContainer(L"schedules", &loaded, TRUE) && ReadFixture(path) == invalid,
          "automatic save destroyed failed-load original");
  }
  WriteFixture(path, "{\"schedules\":[{\"type\":3,\"actions\":[],\"events\":[]}]}");
  Check(Core()->SerializeContainer(L"schedules", &loaded, FALSE), "legacy optional-field defaults rejected");
  Check(Core()->SerializeContainer(L"schedules", &loaded, TRUE), "save after explicit recovery failed");
  SchedulesContainer empty;
  Check(Core()->SerializeContainer(L"schedules", &empty, TRUE), "empty container save reported failure");
  Check(Core()->SerializeContainer(L"schedules", &loaded, FALSE) && loaded.GetEntriesCount() == 0, "empty load did not replace entries");
  DeleteFile(path.c_str());
  Check(Core()->SerializeContainer(L"schedules", &loaded, FALSE), "missing first-run file treated as corruption");
  WIN32_FIND_DATA found;
  const HANDLE temporary = FindFirstFile((directory + L"\\bts*.tmp").c_str(), &found);
  if (temporary != INVALID_HANDLE_VALUE) {
    FindClose(temporary);
  }
  Check(temporary == INVALID_HANDLE_VALUE, "failed save left temporary files");
  Core()->GetRunTimeSet()->user_data_folder_ = old_directory;
  CESettingsSystem settings;
  settings.LoadSettings();
  Check(settings.SaveSettings(), "disposable profile save failed");
  const wchar_t* old_profile = app.m_pszProfileName;
  app.m_pszProfileName = directory.c_str();
  const BOOL failed_profile = settings.SaveSettings();
  app.m_pszProfileName = old_profile;
  Check(!failed_profile, "profile write failure ignored");
  std::cout << "atomic persistence, blocked failed-load saves, transactional schema validation and recovery passed\n";
}

enum class PersistenceFault { none, short_write, write, zero, oversized, flush, close, exception, foreign_name, locked_target };

class FaultPersistence : public CoreObject {
 public:

  PersistenceFault fault_ = PersistenceFault::none;
  int calls_ = 0;
  std::wstring foreign_;
  file_ops::Observer observe_;

 protected:

  BOOL WritePersistence(HANDLE file, const void* data, DWORD size, DWORD* written) override {
    if (fault_ == PersistenceFault::exception) {
      throw std::runtime_error("interrupted persistence");
    }
    if (fault_ == PersistenceFault::zero || fault_ == PersistenceFault::oversized) {
      *written = fault_ == PersistenceFault::zero ? 0 : size + 1;
      return TRUE;
    }
    if (fault_ == PersistenceFault::write && calls_++ > 0) {
      SetLastError(ERROR_DISK_FULL);
      return FALSE;
    }
    return CoreObject::WritePersistence(
        file,
        data,
        fault_ == PersistenceFault::short_write || fault_ == PersistenceFault::write ? std::min<DWORD>(7, size) : size,
        written);
  }

  BOOL FlushPersistence(HANDLE file) override {
    return fault_ == PersistenceFault::flush ? FALSE : CoreObject::FlushPersistence(file);
  }

  BOOL ClosePersistence(HANDLE file) override {
    const BOOL closed = CoreObject::ClosePersistence(file);
    return fault_ == PersistenceFault::close ? FALSE : closed;
  }

  void OnPersistenceCheckpoint(file_ops::Checkpoint point, const std::wstring& path) override {
    if (point == file_ops::Checkpoint::temporary_name && fault_ == PersistenceFault::foreign_name) {
      WriteFixture(path, "foreign file");
      foreign_ = path;
    }
    if (point == file_ops::Checkpoint::temporary_copied) {
      Check(!DeleteFile(path.c_str()), "owned persistence temporary was replaceable");
    }
    if (observe_)
      observe_(point, path);
  }
};

void TestOwnedPersistence() {
  const std::wstring base =
      FixtureDirectory((L"owned-persistence-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  for (int scenario = 0; scenario < 10; ++scenario) {
    const std::wstring directory = base + L"\\" + std::to_wstring(scenario);
    Check(CEFile::CreateFolder(directory.c_str()), "owned persistence folder");
    const std::wstring path = directory + L"\\schedules.json";
    const std::string old = "{\"schedules\":[]}";
    WriteFixture(path, old);
    FaultPersistence core;
    core.fault_ = static_cast<PersistenceFault>(scenario);
    core.GetRunTimeSet()->user_data_folder_ = directory.c_str();
    SchedulesContainer schedules;
    Schedule* schedule = new Schedule;
    schedule->SetAlias(L"new configuration");
    schedules.AddEntry(schedule);
    const HANDLE locked = core.fault_ == PersistenceFault::locked_target
                              ? CreateFile(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr)
                              : INVALID_HANDLE_VALUE;
    Check(core.fault_ != PersistenceFault::locked_target || locked != INVALID_HANDLE_VALUE, "persistence target lock");
    const BOOL saved = core.SerializeContainer(L"schedules", &schedules, TRUE);
    if (locked != INVALID_HANDLE_VALUE)
      CloseHandle(locked);
    const bool success = core.fault_ == PersistenceFault::none || core.fault_ == PersistenceFault::short_write;
    Check((saved != FALSE) == success, ("owned persistence scenario " + std::to_string(scenario)).c_str());
    if (!success)
      Check(ReadFixture(path) == old, "failed persistence damaged last configuration");
    if (!core.foreign_.empty()) {
      Check(ReadFixture(core.foreign_) == "foreign file", "persistence removed foreign temporary");
      Check(DeleteFile(core.foreign_.c_str()), "foreign fixture cleanup");
    }
    WIN32_FIND_DATA found = {};
    const HANDLE find = FindFirstFile((directory + L"\\bts*.tmp").c_str(), &found);
    if (find != INVALID_HANDLE_VALUE)
      FindClose(find);
    Check(find == INVALID_HANDLE_VALUE, "persistence leaked owned temporary");
    core.fault_ = PersistenceFault::none;
    Check(core.SerializeContainer(L"schedules", &schedules, TRUE), "persistence recovery save");
    SchedulesContainer loaded;
    Check(core.SerializeContainer(L"schedules", &loaded, FALSE) && loaded.GetEntriesCount() == 1 &&
              CString(loaded.GetEntry(0)->GetAlias()) == L"new configuration",
          "owned persistence round trip");
  }
  std::cout << "owned persistence temporaries, partial writes, errors, interruption, publication and recovery passed\n";
}

class ContextSchedule : public Schedule {
 public:

  void SetContext(const EventResult& result) {
    trigger_result_ = result;
  }
};

FolderCustom* DeviceFolder(const wchar_t* suffix) {
  FolderCustom* folder = new FolderCustom;
  folder->SetCustomType(CustomFolderType::EVENT_RESULT);
  folder->SetConfiguration(suffix);
  return folder;
}

void TestCustomPaths() {
  FolderCustom folder;
  const std::wstring long_value(5000, L'x');
  Check(SetEnvironmentVariable(L"BACKUPTIME_REGRESSION_PATH", long_value.c_str()), "environment fixture");
  folder.SetCustomType(CustomFolderType::REGISTRY);
  Check(folder.MakePreview(CustomFolderType::ENVIRONMENT, nullptr, L"%BACKUPTIME_REGRESSION_PATH%", 0) == long_value.c_str(),
        "long environment expansion or preview mode failed");
  folder.SetCustomType(CustomFolderType::REGISTRY);
  folder.SetHkey(2);
  picojson::object object;
  folder.Save(object);
  FolderCustom restored;
  Check(restored.Load(object) && restored.GetHkey() == 2, "registry root loaded from wrong field");
  const std::wstring key_name = L"Software\\BackUpTimeRegression\\" + std::to_wstring(GetCurrentProcessId());
  HKEY key = nullptr;
  Check(RegCreateKeyEx(HKEY_CURRENT_USER, key_name.c_str(), 0, nullptr, 0, KEY_SET_VALUE, nullptr, &key, nullptr) == ERROR_SUCCESS,
        "registry fixture creation");
  const wchar_t unterminated[] = {L'p', L'a', L't', L'h'};
  const wchar_t expanded[] = L"%BACKUPTIME_REGRESSION_PATH%";
  const DWORD number = 42;
  Check(RegSetValueEx(key, L"plain", 0, REG_SZ, reinterpret_cast<const BYTE*>(unterminated), sizeof(unterminated)) == ERROR_SUCCESS &&
            RegSetValueEx(key, L"expanded", 0, REG_EXPAND_SZ, reinterpret_cast<const BYTE*>(expanded), sizeof(expanded)) == ERROR_SUCCESS &&
            RegSetValueEx(key, L"number", 0, REG_DWORD, reinterpret_cast<const BYTE*>(&number), sizeof(number)) == ERROR_SUCCESS,
        "registry fixtures write");
  RegCloseKey(key);
  const CString plain = folder.MakePreview(CustomFolderType::REGISTRY, L"plain", key_name.c_str(), 0);
  const CString large = folder.MakePreview(CustomFolderType::REGISTRY, L"expanded", key_name.c_str(), 0);
  const CString rejected = folder.MakePreview(CustomFolderType::REGISTRY, L"number", key_name.c_str(), 0);
  RegDeleteKey(HKEY_CURRENT_USER, key_name.c_str());
  SetEnvironmentVariable(L"BACKUPTIME_REGRESSION_PATH", nullptr);
  Check(plain == L"path" && large == long_value.c_str() && rejected.IsEmpty(), "registry size/type/termination handling");

  ContextSchedule schedule;
  EventResult context;
  context.type = TYPE_EVENT_DEVICE;
  context.event_data = L"X:\\";
  schedule.SetContext(context);
  ActionCopy* copy = new ActionCopy;
  copy->GetSourceFolders()->AddEntry(DeviceFolder(L"copy-source"));
  copy->GetDestinationFolders()->AddEntry(DeviceFolder(L"copy-target"));
  Action7zip* archive = new Action7zip;
  archive->GetSourceFolders()->AddEntry(DeviceFolder(L"archive-source"));
  archive->GetDestinationFolders()->AddEntry(DeviceFolder(L"archive-target"));
  ActionDelete* remove = new ActionDelete;
  remove->GetSourceFolders()->AddEntry(DeviceFolder(L"delete-source"));
  schedule.GetActions()->AddEntry(copy);
  schedule.GetActions()->AddEntry(archive);
  schedule.GetActions()->AddEntry(remove);
  Job job;
  job.SetSchedule(&schedule);
  schedule.GetActions()->DeleteAll();
  ActionsContainer* actions = const_cast<ActionsContainer*>(job.GetActions());
  copy = dynamic_cast<ActionCopy*>(actions->GetEntry(0));
  archive = dynamic_cast<Action7zip*>(actions->GetEntry(1));
  remove = dynamic_cast<ActionDelete*>(actions->GetEntry(2));
  Check(CString(copy->GetSourceFolders()->GetEntry(0)->GetAlias()) == L"X:\\copy-source" &&
            CString(copy->GetDestinationFolders()->GetEntry(0)->GetAlias()) == L"X:\\copy-target" &&
            CString(archive->GetSourceFolders()->GetEntry(0)->GetAlias()) == L"X:\\archive-source" &&
            CString(archive->GetDestinationFolders()->GetEntry(0)->GetAlias()) == L"X:\\archive-target" &&
            CString(remove->GetSourceFolders()->GetEntry(0)->GetAlias()) == L"X:\\delete-source",
        "job lost copied device context");
  std::unique_ptr<FolderCustom> absent(DeviceFolder(L"payload"));
  Check(CString(absent->GetAlias()).IsEmpty(), "missing device context resolved relative path");
  ItemsContainer unresolved;
  Check(!unresolved.AddFolder(absent.get(), FALSE), "unresolved device destination accepted");
  ActionCopy missing_copy;
  missing_copy.GetSourceFolders()->AddEntry(DeviceFolder(L"payload"));
  missing_copy.GetDestinationFolders()->AddEntry(DeviceFolder(L"destination"));
  Check(!missing_copy.StartAction(nullptr), "manual copy without device context succeeded");
  Action7zip missing_archive;
  missing_archive.GetSourceFolders()->AddEntry(DeviceFolder(L"payload"));
  missing_archive.GetDestinationFolders()->AddEntry(DeviceFolder(L"destination"));
  Check(!missing_archive.StartAction(nullptr), "manual archive without device context succeeded");
  ActionDelete missing_delete;
  missing_delete.GetSourceFolders()->AddEntry(DeviceFolder(L"payload"));
  Check(!missing_delete.StartAction(nullptr), "manual delete without device context succeeded");
  absent->SetEventData(context);
  absent->SetConfiguration(L"..\\elsewhere");
  Check(CString(absent->GetAlias()).IsEmpty(), "device suffix escaped root");
  absent->SetConfiguration(L"C:\\elsewhere");
  Check(CString(absent->GetAlias()).IsEmpty(), "device suffix redirected root");
  Check(folder.MakePreview(CustomFolderType::EVENT_RESULT, nullptr, L"payload", 0) == L"EVENT_RESULT_DISK:\\payload",
        "editor event preview placeholder missing");
  std::cout << "long environment/registry paths, root round trip and independent job context passed\n";
}

void CreateJunction(const std::wstring& path, const std::wstring& target) {
  const DWORD attributes = GetFileAttributes(path.c_str());
  if (attributes != INVALID_FILE_ATTRIBUTES) {
    Check((attributes & FILE_ATTRIBUTE_DIRECTORY) && (attributes & FILE_ATTRIBUTE_REPARSE_POINT), "existing fixture is not a junction");
    Check(RemoveDirectory(path.c_str()), "old junction fixture cleanup");
  }
  Check(CreateDirectory(path.c_str(), nullptr) != FALSE, "junction directory fixture");

  struct MountPoint {
    DWORD tag;
    WORD length;
    WORD reserved;
    WORD substitute_offset;
    WORD substitute_length;
    WORD print_offset;
    WORD print_length;
    wchar_t names[2048];
  } data = {};

  const std::wstring substitute = L"\\??\\" + target;
  Check(substitute.size() + target.size() + 2 <= 2048, "junction fixture size");
  data.tag = IO_REPARSE_TAG_MOUNT_POINT;
  data.substitute_length = static_cast<WORD>(substitute.size() * sizeof(wchar_t));
  data.print_offset = data.substitute_length + sizeof(wchar_t);
  data.print_length = static_cast<WORD>(target.size() * sizeof(wchar_t));
  data.length = 8 + data.print_offset + data.print_length + sizeof(wchar_t);
  memcpy(data.names, substitute.c_str(), data.substitute_length);
  memcpy(reinterpret_cast<BYTE*>(data.names) + data.print_offset, target.c_str(), data.print_length);
  const HANDLE handle = CreateFile(
      path.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT | FILE_FLAG_BACKUP_SEMANTICS, nullptr);
  Check(handle != INVALID_HANDLE_VALUE, "open junction fixture");
  DWORD returned = 0;
  const BOOL success = DeviceIoControl(handle, FSCTL_SET_REPARSE_POINT, &data, data.length + 8, nullptr, 0, &returned, nullptr);
  CloseHandle(handle);
  Check(success != FALSE, "create junction fixture");
}

void TestSafeTraversal() {
  const std::wstring base = FixtureDirectory(L"traversal");
  const std::wstring source = base + L"\\source";
  const std::wstring child = source + L"\\child";
  const std::wstring external = base + L"\\external";
  Check(CreateDirectory(source.c_str(), nullptr) || GetLastError() == ERROR_ALREADY_EXISTS, "source fixture");
  Check(CreateDirectory(child.c_str(), nullptr) || GetLastError() == ERROR_ALREADY_EXISTS, "child fixture");
  Check(CreateDirectory(external.c_str(), nullptr) || GetLastError() == ERROR_ALREADY_EXISTS, "external fixture");
  WriteFixture(source + L"\\file.txt", "source");
  WriteFixture(child + L"\\child.txt", "child");
  WriteFixture(external + L"\\keep.txt", "outside selected tree");
  const std::wstring cycle = source + L"\\cycle";
  const std::wstring junction = source + L"\\external";
  CreateJunction(cycle, source);
  CreateJunction(junction, external);
  FilesFolder folder(source.c_str());
  folder.SetContent(TRUE);
  {
    ItemsContainer items;
    Check(items.AddFolder(&folder) && items.GetTypesCount(TYPE_ITEM_FILE) == 2 && items.GetTypesCount(TYPE_ITEM_FOLDER) == 1,
          "traversal followed junction cycle or external target");
    Check(!MoveFileEx(child.c_str(), (source + L"\\renamed").c_str(), 0), "enumerated directory was replaceable");
    const HANDLE writable = CreateFile(child.c_str(),
                                       GENERIC_WRITE,
                                       FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                       nullptr,
                                       OPEN_EXISTING,
                                       FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT,
                                       nullptr);
    if (writable != INVALID_HANDLE_VALUE) {
      CloseHandle(writable);
    }
    Check(writable == INVALID_HANDLE_VALUE, "enumerated directory could be converted to a reparse point");
  }
  FilesFolder selected_link(junction.c_str());
  ItemsContainer linked;
  Check(!linked.AddFolder(&selected_link), "selected root junction accepted");
  FilesFolder beneath_link((junction + L"\\keep.txt").c_str());
  ItemsContainer beneath;
  Check(!beneath.AddFolder(&beneath_link), "selected path through junction ancestor accepted");
  ActionDelete remove;
  FilesFolder* delete_folder = new FilesFolder(source.c_str());
  delete_folder->SetContent(TRUE);
  remove.GetSourceFolders()->AddEntry(delete_folder);
  Check(remove.StartAction(nullptr), "safe regular-tree delete failed");
  Check(ReadFixture(external + L"\\keep.txt") == "outside selected tree", "delete escaped selected tree");
  Check(GetFileAttributes((source + L"\\file.txt").c_str()) == INVALID_FILE_ATTRIBUTES &&
            GetFileAttributes(child.c_str()) == INVALID_FILE_ATTRIBUTES,
        "regular descendants not deleted");
  // Remove only the junction objects. Both targets are disposable test folders.
  Check(RemoveDirectory(cycle.c_str()) && RemoveDirectory(junction.c_str()), "junction fixture cleanup");
  std::cout << "junction cycles, external/root/ancestor links, directory mutation guards and bounded delete passed\n";
}

void AddBackupFolder(FoldersContainer* folders, const std::wstring& path, BOOL content = TRUE) {
  FilesFolder* folder = new FilesFolder(path.c_str());
  folder->SetContent(content);
  folders->AddEntry(folder);
}

void SeedBackupProgress(AdvancedFilter* filter, const FILETIME& time) {
  filter->SetOptionOnlyNewAndModified(TRUE);
  filter->SetOptionCopyFullSourceEveryValue(10);
  filter->SetOptionCopyFullSourceEveryType(enTYPE_BACKUPS_COUNT);
  picojson::object object;
  filter->Save(object);
  object["time_of_last_backup"] = picojson::value(static_cast<int64_t>(BackupTicks(time)));
  object["time_of_last_full_backup"] = picojson::value(static_cast<int64_t>(BackupTicks(time)));
  object["backups_since_full_source"] = picojson::value(int64_t(2));
  Check(filter->Load(object), "backup progress fixture");
}

void CheckUnchangedProgress(AdvancedFilter* filter, const FILETIME& time) {
  picojson::object saved;
  filter->Save(saved);
  Check(BackupTicks(filter->GetTimeOfLastBackup()) == BackupTicks(time) && filter->GetBackupsSinceFullSource() == 2 &&
            static_cast<uint64_t>(picojson::getInt64(saved, "time_of_last_full_backup", 0)) == BackupTicks(time),
        "failed backup advanced time/count/full progress");
}

class CountingResultAction : public ActionPause {
 public:

  CountingResultAction(std::shared_ptr<int> calls, BOOL result) : calls_(calls), result_(result) {
  }

  EntryPointer GetNewCopy() override {
    return new CountingResultAction(*this);
  }

  BOOL StartAction(const Job*) override {
    ++*calls_;
    return result_;
  }

 private:

  std::shared_ptr<int> calls_;
  BOOL result_;
};

void TestActionFailureChain() {
  const std::wstring base =
      FixtureDirectory((L"failure-chain-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  for (int scenario = 0; scenario < 3; ++scenario) {
    const std::wstring source = base + L"\\" + std::to_wstring(scenario) + L"\\source";
    const std::wstring target = base + L"\\" + std::to_wstring(scenario) + L"\\target";
    Check(CEFile::CreateFolder(source.c_str()) && CEFile::CreateFolder(target.c_str()), "failure chain roots");
    WriteFixture(source + L"\\payload.txt", "new source data");
    WriteFixture(target + L"\\payload.txt", "old backup");
    ContextSchedule schedule;
    auto* copy = new ActionCopy;
    AddBackupFolder(copy->GetSourceFolders(), scenario == 1 ? source + L"\\missing" : source);
    AddBackupFolder(copy->GetDestinationFolders(), target);
    auto* remove = new ActionDelete;
    AddBackupFolder(remove->GetSourceFolders(), source);
    schedule.GetActions()->AddEntry(copy);
    schedule.GetActions()->AddEntry(remove);
    Job job;
    job.SetSchedule(&schedule);
    const HANDLE locked =
        scenario == 0 ? CreateFile((target + L"\\payload.txt").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr)
                      : INVALID_HANDLE_VALUE;
    Check(scenario != 0 || locked != INVALID_HANDLE_VALUE, "failure chain target lock");
    job.StartActions();
    if (locked != INVALID_HANDLE_VALUE) {
      CloseHandle(locked);
    }
    if (scenario == 2) {
      // Windows can keep a successful deletion pending while a scanner holds a
      // share-delete handle opened during the preceding native copy.
      const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
      while (CEFile::IsExist((source + L"\\payload.txt").c_str()) && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::yield();
      }
    }
    Check(
        scenario == 2 ? !CEFile::IsExist((source + L"\\payload.txt").c_str()) : ReadFixture(source + L"\\payload.txt") == "new source data",
        ("failure-chain source preservation/deletion: " + std::to_string(scenario)).c_str());
    Check(ReadFixture(target + L"\\payload.txt") == (scenario == 2 ? "new source data" : "old backup"), "failure-chain destination result");
  }
  for (BOOL succeed : {FALSE, TRUE}) {
    ContextSchedule schedule;
    auto first = std::make_shared<int>(0), second = std::make_shared<int>(0);
    schedule.GetActions()->AddEntry(new CountingResultAction(first, succeed));
    schedule.GetActions()->AddEntry(new CountingResultAction(second, TRUE));
    Job job;
    job.SetSchedule(&schedule);
    job.StartActions();
    Check(*first == 1 && *second == (succeed ? 1 : 0), "action-chain failure did not stop later actions");
  }
  std::cout << "failed backup suppresses later deletion/actions; successful copy-delete chains still run\n";
}

class ControlledArchive : public Action7zip {
 public:

  bool succeed_ = true;
  int writes_ = 0;
  int queued_files_ = -1;
  std::vector<int> destination_counts_;

 protected:

  BOOL WriteArchive(CE7Zip* archive, LPCWSTR path) override {
    ++writes_;
    queued_files_ = archive->GetFileCount();
    destination_counts_.push_back(queued_files_);
    if (!succeed_) {
      return FALSE;
    }
    WriteFixture(path, "controlled archive writer fixture");
    return TRUE;
  }
};

class ControlledUpdater : public CEUpdaterService {
 public:

  std::atomic<bool> entered_{false};
  std::atomic<bool> finished_{false};
  bool fail_ = false;
  bool complete_ = false;

  bool Start() {
    return StartWorker();
  }

  ~ControlledUpdater() override {
    Shutdown();
  }

 protected:

  void RunWorker() override {
    Check(AfxGetThread() != nullptr, "updater worker lacks MFC thread state");
    entered_ = true;
    if (fail_) {
      throw std::runtime_error("controlled updater error");
    }
    if (!complete_) {
      WaitForStop(INFINITE);
    }
    finished_ = true;
  }
};

class FailedStartJobs : public JobsContainer {
 protected:

  CWinThread* CreateWorker(Job*) override {
    return nullptr;
  }
};

class SubmittedSchedule : public Schedule {
 public:

  bool reject_ = false;
  bool throw_start_ = false;

 protected:

  BOOL SubmitJob() override {
    if (throw_start_) {
      throw std::runtime_error("controlled job submission failure");
    }
    if (reject_) {
      FailedStartJobs jobs;
      return jobs.StartNew(this);
    }
    return Schedule::SubmitJob();
  }
};

class SnapshotAction : public ActionPause {
 public:

  explicit SnapshotAction(const std::shared_ptr<std::atomic<int>>& completed) : completed_(completed) {
  }

  Entry* GetNewCopy() override {
    return new SnapshotAction(completed_);
  }

  BOOL StartAction(const Job* job) override {
    Sleep(10);
    Check(job && CString(job->GetScheduleName()) == L"delete after trigger", "deleted schedule lost its snapshot");
    ++*completed_;
    return TRUE;
  }

 private:

  std::shared_ptr<std::atomic<int>> completed_;
};

class EditedSchedule : public Schedule {
 public:

  INT_PTR editor_result_ = IDCANCEL;
  bool original_unchanged_ = false;

 protected:

  INT_PTR RunEditor(Schedule* draft) override {
    const CString old_alias(GetAlias());
    const int old_actions = GetActions()->GetEntriesCount();
    draft->SetAlias(L"edited schedule");
    draft->SetDescription(L"edited description");
    draft->SetActive(FALSE);
    draft->SetDeleteAfterEvent(TRUE);
    draft->GetActions()->DeleteAll();
    draft->GetEvents()->DeleteAll();
    draft->GetEvents()->AddEntry(new EventDevice);
    original_unchanged_ = CString(GetAlias()) == old_alias && GetActions()->GetEntriesCount() == old_actions;
    return editor_result_;
  }
};

class MockProcess : public ActionExecute {
 public:

  INT_PTR status_ = 0;

 protected:

  HINSTANCE LaunchProcess() override {
    return reinterpret_cast<HINSTANCE>(status_);
  }
};

class MockPower : public ActionPower {
 public:

  bool prepare_ = true;
  bool succeed_ = true;
  UINT flags_ = 0;
  DWORD reason_ = 0;
  int exits_ = 0;
  int hibernates_ = 0;
  BOOL forced_hibernate_ = FALSE;

 protected:

  BOOL PreparePowerAction() override {
    if (prepare_) {
      Core()->GetRunTimeSet()->shutdown_in_progress_ = TRUE;
    }
    return prepare_;
  }

  BOOL RequestExit(UINT requested, DWORD why) override {
    flags_ = requested;
    reason_ = why;
    ++exits_;
    return succeed_;
  }

  BOOL RequestHibernate(BOOL force) override {
    forced_hibernate_ = force;
    ++hibernates_;
    return succeed_;
  }
};

std::vector<BYTE> HiddenDialogTemplate(UINT id) {
  const HRSRC resource = FindResource(AfxGetResourceHandle(), MAKEINTRESOURCE(id), RT_DIALOG);
  Check(resource != nullptr, "dialog resource missing");
  const DWORD size = SizeofResource(AfxGetResourceHandle(), resource);
  const BYTE* data = static_cast<const BYTE*>(LockResource(LoadResource(AfxGetResourceHandle(), resource)));
  Check(data && size > 16, "dialog resource truncated");
  std::vector<BYTE> bytes(data, data + size);
  // DIALOGEX places style at byte 12; ordinary DLGTEMPLATE starts with style.
  const size_t style_offset = *reinterpret_cast<const WORD*>(data + 2) == 0xFFFF ? 12 : 0;
  *reinterpret_cast<DWORD*>(bytes.data() + style_offset) &= ~DWORD(WS_VISIBLE);
  return bytes;
}

class ValidationScheduleDialog : public ScheduleDialog {
 public:

  explicit ValidationScheduleDialog(Schedule* schedule) : ScheduleDialog(schedule) {
  }

  int rejected_ = 0;

  void Apply() {
    OnOK();
  }

 protected:

  BOOL OnInitDialog() override {
    return CDialog::OnInitDialog();
  }

  void DoDataExchange(CDataExchange* data) override {
    if (data->m_bSaveAndValidate) {
      ++rejected_;
      AfxThrowUserException();
    }
  }
};

class PeriodicDialog : public EventTimeDialog {
 public:

  explicit PeriodicDialog(EventTime* event) : EventTimeDialog(event) {
  }

  void Apply() {
    OnOK();
  }
};

void TestUiAndActions() {
  DeviceEventDispatcher dispatcher([](const std::wstring&, std::wstring* name) {
    *name = L"backup volume";
    return true;
  });
  DEV_BROADCAST_VOLUME volume = {};
  volume.dbcv_size = sizeof(volume);
  volume.dbcv_devicetype = DBT_DEVTYP_VOLUME;
  volume.dbcv_unitmask = (DWORD(1) << 4) | (DWORD(1) << 25);
  const auto* header = reinterpret_cast<const DEV_BROADCAST_HDR*>(&volume);
  auto arrivals = dispatcher.ReadNotification(DBT_DEVICEARRIVAL, header);
  Check(arrivals.size() == 2 && arrivals[0].message_data == L"E:\\" && arrivals[1].message_data == L"Z:\\",
        "multi-volume arrival lost drive");
  auto removals = dispatcher.ReadNotification(DBT_DEVICEREMOVECOMPLETE, header);
  Check(removals.size() == 2 && removals[0].message_data_name == L"backup volume" && removals[1].message_data_name == L"backup volume",
        "device removal lost cached name");
  int reads = 0;
  DeviceEventDispatcher cached([&](const std::wstring&, std::wstring* name) {
    ++reads;
    *name = L"startup volume";
    return true;
  });
  cached.Prime(DWORD(1) << 4);
  auto initial_removal = cached.ReadNotification(DBT_DEVICEREMOVECOMPLETE, header);
  Check(reads == 1 && initial_removal[0].message_data_name == L"startup volume" && initial_removal[1].message_data_name.empty(),
        "removal queried a departed volume");
  Check(dispatcher.ReadNotification(DBT_DEVICEARRIVAL, nullptr).empty(), "null device notification accepted");
  volume.dbcv_size = sizeof(DEV_BROADCAST_HDR);
  Check(dispatcher.ReadNotification(DBT_DEVICEARRIVAL, header).empty(), "truncated device notification accepted");
  volume.dbcv_size = sizeof(volume);
  volume.dbcv_unitmask = DWORD(1) << 31;
  Check(dispatcher.ReadNotification(DBT_DEVICEARRIVAL, header).empty(), "invalid device drive mask accepted");
  volume.dbcv_unitmask = 0;
  Check(dispatcher.ReadNotification(DBT_DEVICEARRIVAL, header).empty(), "empty device drive mask accepted");
  volume.dbcv_devicetype = DBT_DEVTYP_HANDLE;
  Check(dispatcher.ReadNotification(DBT_DEVICEARRIVAL, header).empty(), "non-volume device notification accepted");

  EventDevice device;
  device.SetStateFilter(DeviceState::DISCONNECTED, TRUE);
  device.SetDeviceName(L"backup*");
  EventResult event_result;
  Check(device.Check(removals[0], event_result) && event_result.event_data == L"E:\\", "cached removal did not trigger name mask");
  Check(!device.Check(arrivals[0], event_result) && event_result.event_data.empty(), "stale device result triggered wrong state");
  EventData invalid = removals[0];
  invalid.message_data = L"..\\";
  Check(!device.Check(invalid, event_result), "invalid device context triggered");
  invalid = removals[0];
  invalid.type = TYPE_EVENT_TIME;
  Check(!device.Check(invalid, event_result), "wrong event type triggered device action");

  EventTime periodic;
  Check(periodic.ConfigurePeriodicity(TRUE, Periodicity::MINUTES, 3), "periodic configuration");
  Check(periodic.ConfigurePeriodicity(FALSE, Periodicity::MINUTES, 0) && periodic.GetPeriodicity() == Periodicity::NO_PERIODICITY &&
            periodic.GetPeriodicityValue() == 1,
        "disabled periodicity retained old repeat");
  Check(!periodic.ConfigurePeriodicity(TRUE, Periodicity::NO_PERIODICITY, 3) &&
            !periodic.ConfigurePeriodicity(TRUE, Periodicity::MINUTES, 0) &&
            !periodic.ConfigurePeriodicity(TRUE, Periodicity::DAYS, 65001) && periodic.GetPeriodicity() == Periodicity::NO_PERIODICITY,
        "invalid periodic input mutated event");
  Check(periodic.ConfigurePeriodicity(TRUE, Periodicity::HOURS, 7) && periodic.GetPeriodicityValue() == 7, "periodicity re-enable");

  EditedSchedule editing;
  editing.SetAlias(L"original schedule");
  editing.GetActions()->AddEntry(new ActionPause);
  editing.GetEvents()->AddEntry(new EventTime);
  picojson::object before, after;
  editing.Save(before);
  Check(!editing.Edit() && editing.original_unchanged_, "cancelled editor modified original while open");
  editing.Save(after);
  Check(picojson::value(before).serialize() == picojson::value(after).serialize(), "cancelled editor retained draft mutations");
  editing.editor_result_ = IDOK;
  Check(editing.Edit() && editing.original_unchanged_ && CString(editing.GetAlias()) == L"edited schedule" &&
            CString(editing.GetDescription()) == L"edited description" && !editing.IsActive() && editing.IsDeleteAfterEvent() &&
            editing.GetActions()->GetEntriesCount() == 0 && editing.GetEvents()->GetEntry(0)->GetType() == TYPE_EVENT_DEVICE,
        "accepted editor did not publish its draft");

  CWnd host;
  std::cout << "periodic toggles and edit transaction passed\n";
  Check(host.CreateEx(0, AfxRegisterWndClass(0), L"hidden regression host", WS_OVERLAPPED, CRect(0, 0, 400, 300), nullptr, 0),
        "hidden UI fixture creation");
  {
    Schedule original;
    original.SetAlias(L"validation schedule");
    ValidationScheduleDialog dialog(&original);
    auto resource = HiddenDialogTemplate(ScheduleDialog::IDD);
    Check(dialog.CreateIndirect(reinterpret_cast<LPCDLGTEMPLATE>(resource.data()), &host), "hidden validation dialog");
    Check(!dialog.IsWindowVisible(), "validation regression showed a dialog");
    dialog.active_ = FALSE;
    dialog.Apply();
    Check(dialog.rejected_ == 1 && original.IsActive() && ::IsWindow(dialog.GetSafeHwnd()), "dialog ignored failed validation");
    dialog.DestroyWindow();
  }
  {
    EventTime repeated;
    Check(repeated.ConfigurePeriodicity(TRUE, Periodicity::MINUTES, 3), "dialog periodic fixture");
    PeriodicDialog dialog(&repeated);
    auto resource = HiddenDialogTemplate(EventTimeDialog::IDD);
    Check(dialog.CreateIndirect(reinterpret_cast<LPCDLGTEMPLATE>(resource.data()), &host), "hidden periodic dialog");
    Check(!dialog.IsWindowVisible(), "periodic regression showed a dialog");
    dialog.periodicity_.SetCheck(FALSE);
    dialog.Apply();
    Check(repeated.GetPeriodicity() == Periodicity::NO_PERIODICITY, "unchecked dialog periodicity retained repeat");
    if (::IsWindow(dialog.GetSafeHwnd())) {
      dialog.DestroyWindow();
    }
  }
  CEListCtrl list;
  Check(list.Create(WS_CHILD | LVS_REPORT, CRect(0, 0, 300, 100), &host, IDC_TEST_SCHEDULE_LIST), "hidden schedule list fixture");
  SchedulesContainer schedules;
  auto completed = std::make_shared<std::atomic<int>>(0);
  for (int i = 0; i < 3; ++i) {
    auto* schedule = new SubmittedSchedule;
    schedule->reject_ = i == 1;
    schedule->SetAlias(L"delete after trigger");
    schedule->SetDeleteAfterEvent(TRUE);
    auto* trigger = new EventDevice;
    trigger->SetLastActivationTime(CompactTime(0));
    trigger->SetStateFilter(DeviceState::DISCONNECTED, TRUE);
    schedule->GetEvents()->AddEntry(trigger);
    schedule->GetActions()->AddEntry(new SnapshotAction(completed));
    schedules.AddAndList(schedule, &list);
  }
  int detached = 0;
  const auto detach = [&](Schedule* schedule) {
    Check(schedules.SearchBy(schedule) >= 0 && list.CtrlDeleteItem(schedule), "schedule released before removing UI observer");
    ++detached;
  };
  Check(schedules.Check(removals[0], detach) && detached == 2 && schedules.GetEntriesCount() == 1 && list.GetItemCount() == 1,
        "accepted trigger deletion skipped neighbors or deleted rejected job");
  auto* rejected = static_cast<SubmittedSchedule*>(schedules.GetEntry(0));
  Check(!rejected->StartActions(), "rejected job reported accepted");
  const uint64_t previous = static_cast<Event*>(rejected->GetEvents()->GetEntry(0))->GetLastActivationTime().data_;
  rejected->throw_start_ = true;
  bool caught = false;
  try {
    schedules.Check(removals[0], detach);
  } catch (const std::runtime_error&) {
    caught = true;
  }
  Check(caught && schedules.GetEntriesCount() == 1 &&
            static_cast<Event*>(rejected->GetEvents()->GetEntry(0))->GetLastActivationTime().data_ == previous,
        "failed submission consumed trigger or schedule");
  rejected->throw_start_ = false;
  rejected->reject_ = false;
  Check(schedules.Check(removals[0], detach) && schedules.GetEntriesCount() == 0 && list.GetItemCount() == 0 && detached == 3,
        "accepted retry did not delete one-shot schedule");
  Core()->GetJobs()->WaitForAll();
  Core()->GetJobs()->FreeMemory();
  Check(*completed == 3, "deleted schedules lost accepted workers");
  auto* timed_schedule = new SubmittedSchedule;
  timed_schedule->SetAlias(L"delete after trigger");
  timed_schedule->SetDeleteAfterEvent(TRUE);
  timed_schedule->reject_ = true;
  EventData tick;
  tick.type = TYPE_EVENT_TIME;
  auto* timed_event = new EventTime;
  timed_event->SetActivationTime(tick.time);
  timed_schedule->GetEvents()->AddEntry(timed_event);
  timed_schedule->GetActions()->AddEntry(new SnapshotAction(completed));
  schedules.AddAndList(timed_schedule, &list);
  Check(!schedules.Check(tick, detach) && timed_event->GetLastActivationTime().IsEmpty() && CString(timed_schedule->GetInfo()).IsEmpty(),
        "rejected worker consumed a time event or advanced schedule progress");
  timed_schedule->reject_ = false;
  Check(schedules.Check(tick, detach) && schedules.GetEntriesCount() == 0 && detached == 4,
        "time event could not retry in the same minute after rejected submission");
  Core()->GetJobs()->WaitForAll();
  Core()->GetJobs()->FreeMemory();
  Check(*completed == 4, "accepted time retry did not run");
  FailedStartJobs failed_jobs;
  Check(!failed_jobs.StartNew(nullptr) && failed_jobs.GetSize() == 0, "null job accepted");

  MockProcess process;
  std::cout << "accepted schedule deletion and retry passed\n";
  process.SetInfo(L"mock program");
  for (INT_PTR status : {INT_PTR(0), INT_PTR(2), INT_PTR(32)}) {
    process.status_ = status;
    Check(!process.StartAction(nullptr), "ShellExecute error succeeded");
  }
  process.status_ = 33;
  Check(process.StartAction(nullptr), "ShellExecute success failed");
  process.status_ = (INT_PTR(1) << 40) | 33;
  Check(process.StartAction(nullptr), "x64 ShellExecute result truncated");

  MockPower power;
  for (UINT operation = 0; operation < 3; ++operation) {
    power.SetOperation(operation);
    power.SetForce(TRUE);
    const UINT expected_flags = (operation == 0 ? EWX_SHUTDOWN : operation == 1 ? EWX_REBOOT : EWX_LOGOFF) | EWX_FORCE;
    Check(power.StartAction(nullptr) && power.flags_ == expected_flags && power.reason_ != 0 && power.reason_ != EWX_FORCE,
          "power force flag passed as shutdown reason");
    power.SetForce(FALSE);
    Check(power.StartAction(nullptr) && !(power.flags_ & EWX_FORCE), "power non-force action retained force");
  }
  power.succeed_ = false;
  Check(!power.StartAction(nullptr) && !Core()->GetRunTimeSet()->shutdown_in_progress_, "power failure retained silent shutdown");
  power.SetHibernate(TRUE);
  power.SetForce(TRUE);
  power.succeed_ = true;
  Check(power.StartAction(nullptr) && power.hibernates_ == 1 && power.forced_hibernate_, "hibernate request flags/result");
  power.succeed_ = false;
  Check(!power.StartAction(nullptr) && !Core()->GetRunTimeSet()->shutdown_in_progress_, "hibernate failure ignored");
  power.prepare_ = false;
  const int previous_calls = power.hibernates_ + power.exits_;
  Check(!power.StartAction(nullptr) && power.hibernates_ + power.exits_ == previous_calls, "failed power preparation executed operation");
  power.prepare_ = true;
  power.SetOperation(3);
  Check(!power.StartAction(nullptr) && power.hibernates_ + power.exits_ == previous_calls, "invalid power operation executed");

  CERichEditCtrl rich;
  std::cout << "mocked process and power requests passed\n";
  Check(rich.Create(WS_CHILD | ES_MULTILINE, CRect(0, 110, 300, 250), &host, IDC_TEST_RICH_EDIT), "hidden rich-edit fixture");
  const std::wstring unicode = L"\u041f\u0440\u0438\u0432\u0435\u0442 \u4f60\u597d \xd83d\xde00\r\nsecond line\r\n";
  rich.SetWindowText(unicode.c_str());
  rich.SetSel(1, 3);
  std::wstring text = L"previous value";
  Check(rich.RtfToTxt(&text) && text == unicode && text.c_str()[text.size()] == 0, "rich-edit UTF-16/CRLF conversion corrupted text");
  LONG start = 0, end = 0;
  rich.GetSel(start, end);
  Check(start == 1 && end == 3, "rich-edit conversion changed selection");
  rich.SetWindowText(L"");
  Check(rich.RtfToTxt(&text) && text.empty(), "empty rich-edit conversion failed");
  Check(!rich.RtfToTxt(nullptr), "null rich-edit output accepted");
  rich.DestroyWindow();
  text = L"stale output";
  Check(!rich.RtfToTxt(&text) && text.empty(), "invalid rich-edit window retained stale output");
  list.DestroyWindow();
  host.DestroyWindow();
  std::cout << "accepted trigger deletion, job retry, cancelled/committed edits, cached devices, periodic toggles, mocked actions and "
               "Unicode text passed\n";
}

class ObservedDelete : public ActionDelete {
 public:

  std::function<void(file_ops::Checkpoint, const std::wstring&)> observe_;

  void OnFileCheckpoint(file_ops::Checkpoint point, const std::wstring& path) override {
    if (observe_) {
      observe_(point, path);
    }
  }
};

void TestDeleteIdentitySafety() {
  const std::wstring base =
      FixtureDirectory((L"safe-delete-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  for (int scenario = 0; scenario < 7; ++scenario) {
    const std::wstring root = base + L"\\" + std::to_wstring(scenario);
    Check(CEFile::CreateFolder(root.c_str()), "safe delete directory");
    const std::wstring selected = root + L"\\z-candidate";
    if (scenario == 2) {
      Check(CreateDirectory(selected.c_str(), nullptr), "safe delete child directory");
    } else {
      WriteFixture(selected, "original candidate");
    }
    WriteFixture(root + L"\\a-retain.txt", "stop after failure");
    if (scenario == 3 || scenario == 4 || scenario == 5 || scenario == 6) {
      Check(SetFileAttributes(selected.c_str(), FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN), "safe delete readonly fixture");
    }
    std::wstring peer = base + L"\\peer.txt";
    if (scenario == 3) {
      Check(CreateHardLink(peer.c_str(), selected.c_str(), nullptr), "delete peer fixture");
    }
    ObservedDelete remove;
    AddBackupFolder(remove.GetSourceFolders(), root);
    bool visited = false;
    remove.observe_ = [&](file_ops::Checkpoint point, const std::wstring& path) {
      if (visited || path != selected) {
        return;
      }
      if (point == file_ops::Checkpoint::before_delete && (scenario == 0 || scenario == 1)) {
        visited = true;
        if (scenario == 0) {
          Check(DeleteFile(path.c_str()), "delete replacement fixture");
        }
        WriteFixture(path, "new file after enumeration must survive");
      } else if (point == file_ops::Checkpoint::directory_unlocked && scenario == 2) {
        visited = true;
        Check(RemoveDirectory(path.c_str()) && CreateDirectory(path.c_str(), nullptr), "delete directory replacement fixture");
      } else if (point == file_ops::Checkpoint::before_disposition && (scenario == 5 || scenario == 6)) {
        visited = true;
        if (scenario == 6) {
          throw std::runtime_error("injected delete interruption");
        }
        // Metadata-only operations can still change this pinned file's flags.
        // Force disposition to fail after the app cleared read-only.
        Check(SetFileAttributes(path.c_str(), FILE_ATTRIBUTE_READONLY), "force disposition failure");
      }
    };
    const HANDLE locked =
        scenario == 4 ? CreateFile(selected.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr)
                      : INVALID_HANDLE_VALUE;
    Check(scenario != 4 || locked != INVALID_HANDLE_VALUE, "safe delete lock");
    bool succeeded = false, interrupted = false;
    try {
      succeeded = remove.StartAction(nullptr) != FALSE;
    } catch (const std::runtime_error&) {
      if (scenario != 6) {
        throw;
      }
      interrupted = true;
    }
    if (locked != INVALID_HANDLE_VALUE) {
      CloseHandle(locked);
    }
    Check(!succeeded && interrupted == (scenario == 6) && CEFile::IsExist(selected.c_str()),
          ("unsafe deletion accepted: " + std::to_string(scenario)).c_str());
    if (scenario != 2) {
      Check(ReadFixture(root + L"\\a-retain.txt") == "stop after failure", "delete continued after stale/failed file");
    }
    if (scenario >= 3) {
      Check((GetFileAttributes(selected.c_str()) & (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN)) ==
                (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN),
            "failed delete lost original attributes");
    }
    if (scenario == 3) {
      Check(ReadFixture(peer) == "original candidate" && (GetFileAttributes(peer.c_str()) & FILE_ATTRIBUTE_READONLY),
            "delete changed a hardlink peer");
    }
  }
  const std::wstring good = base + L"\\good";
  Check(CEFile::CreateFolder((good + L"\\empty").c_str()), "successful readonly delete directories");
  WriteFixture(good + L"\\file.txt", "delete this");
  WriteFixture(base + L"\\writable-peer.txt", "keep this peer");
  Check(CreateHardLink((good + L"\\writable-link.txt").c_str(), (base + L"\\writable-peer.txt").c_str(), nullptr),
        "writable delete hardlink");
  Check(SetFileAttributes((good + L"\\file.txt").c_str(), FILE_ATTRIBUTE_READONLY) &&
            SetFileAttributes((good + L"\\empty").c_str(), FILE_ATTRIBUTE_READONLY),
        "successful readonly flags");
  ActionDelete remove;
  AddBackupFolder(remove.GetSourceFolders(), good);
  remove.SetOptionDeleteReadOnly(FALSE);
  Check(!remove.StartAction(nullptr) && (GetFileAttributes((good + L"\\file.txt").c_str()) & FILE_ATTRIBUTE_READONLY),
        "disabled readonly deletion changed protected file");
  remove.SetOptionDeleteReadOnly(TRUE);
  Check(remove.StartAction(nullptr) && !CEFile::IsExist((good + L"\\file.txt").c_str()) && !CEFile::IsExist((good + L"\\empty").c_str()),
        "successful readonly deletion failed");
  Check(ReadFixture(base + L"\\writable-peer.txt") == "keep this peer", "writable hardlink deletion changed its peer");
  std::cout << "Delete stale files/directories, hardlinks, failed/exception attributes and successful readonly removal passed\n";
}

class ObservedCopy : public ActionCopy {
 public:

  std::function<void(file_ops::Checkpoint, const std::wstring&)> observe_;

  void OnFileCheckpoint(file_ops::Checkpoint point, const std::wstring& path) override {
    if (observe_) {
      observe_(point, path);
    }
  }
};

void TestNativeCopySafety() {
  const std::wstring base =
      FixtureDirectory((L"native-copy-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  const std::wstring source = base + L"\\source", target = base + L"\\target";
  Check(CEFile::CreateFolder(source.c_str()) && CEFile::CreateFolder(target.c_str()), "native copy directories");
  WriteFixture(source + L"\\payload.txt", "authoritative payload");
  WriteFixture(source + L"\\peer.txt", "protected source peer");
  WriteFixture(source + L"\\payload.txt:details", "alternate stream");
  Check(CreateHardLink((target + L"\\payload.txt").c_str(), (source + L"\\peer.txt").c_str(), nullptr), "copy hardlink fixture");
  Check(SetFileAttributes((source + L"\\peer.txt").c_str(), FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN), "copy peer attributes");
  ActionCopy copy;
  AddBackupFolder(copy.GetSourceFolders(), source);
  AddBackupFolder(copy.GetDestinationFolders(), target);
  const FILETIME baseline = BackupTime(132000000000000000ULL);
  SeedBackupProgress(&copy, baseline);
  Check(!copy.StartAction(nullptr) && ReadFixture(source + L"\\peer.txt") == "protected source peer" &&
            (GetFileAttributes((source + L"\\peer.txt").c_str()) & (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN)) ==
                (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN),
        "native copy changed a read-only source hardlink peer");
  CheckUnchangedProgress(&copy, baseline);
  Check(SetFileAttributes((source + L"\\peer.txt").c_str(), FILE_ATTRIBUTE_HIDDEN), "writable peer fixture");
  Check(copy.StartAction(nullptr) && ReadFixture(target + L"\\payload.txt") == "authoritative payload" &&
            ReadFixture(source + L"\\peer.txt") == "protected source peer" &&
            (GetFileAttributes((source + L"\\peer.txt").c_str()) & FILE_ATTRIBUTE_HIDDEN) &&
            ReadFixture(target + L"\\payload.txt:details") == "alternate stream",
        "native replacement changed source or lost metadata/streams");
  Check(DeleteFile((target + L"\\payload.txt").c_str()) &&
            CreateHardLink((target + L"\\payload.txt").c_str(), (source + L"\\payload.txt").c_str(), nullptr),
        "equal metadata copy link");
  Check(copy.StartAction(nullptr), "incremental copy could not break source/target hardlink");
  WriteFixture(target + L"\\payload.txt", "target edit");
  Check(ReadFixture(source + L"\\payload.txt") == "authoritative payload", "incremental copy retained source/target hardlink");

  ObservedCopy substituted;
  AddBackupFolder(substituted.GetSourceFolders(), source + L"\\payload.txt");
  AddBackupFolder(substituted.GetDestinationFolders(), target);
  std::wstring foreign;
  substituted.observe_ = [&](file_ops::Checkpoint point, const std::wstring& path) {
    if (point == file_ops::Checkpoint::temporary_copied) {
      Check(DeleteFile(path.c_str()), "copy temporary substitution");
      WriteFixture(path, "foreign temporary");
      foreign = path;
    }
  };
  Check(!substituted.StartAction(nullptr) && !foreign.empty() && ReadFixture(foreign) == "foreign temporary" &&
            ReadFixture(target + L"\\payload.txt") == "target edit",
        "copy published/cleaned a substituted temporary");
  substituted.observe_ = file_ops::Observer();
  const HANDLE locked = CreateFile((target + L"\\payload.txt").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
  Check(locked != INVALID_HANDLE_VALUE, "native copy locked target");
  const BOOL replaced = substituted.StartAction(nullptr);
  CloseHandle(locked);
  Check(!replaced && ReadFixture(target + L"\\payload.txt") == "target edit", "failed native replacement damaged old output");

  const std::wstring external = base + L"\\external";
  Check(CEFile::CreateFolder(external.c_str()), "copy external directory");
  WriteFixture(external + L"\\keep.txt", "external unchanged");
  const std::wstring junction = base + L"\\junction";
  CreateJunction(junction, external);
  ActionCopy unsafe;
  AddBackupFolder(unsafe.GetSourceFolders(), source);
  AddBackupFolder(unsafe.GetDestinationFolders(), base + L"\\must-not-create");
  AddBackupFolder(unsafe.GetDestinationFolders(), junction);
  Check(!unsafe.StartAction(nullptr) && !CEFile::IsExist((base + L"\\must-not-create").c_str()) &&
            !CEFile::IsExist((external + L"\\payload.txt").c_str()),
        "copy preflight followed a destination junction or mutated another target");
  Check(CEFile::CreateFolder((source + L"\\child").c_str()), "child source directory");
  WriteFixture(source + L"\\child\\keep.txt", "child payload");
  CreateJunction(target + L"\\child", external);
  Check(!copy.StartAction(nullptr) && ReadFixture(external + L"\\keep.txt") == "external unchanged",
        "copy followed destination child junction");
  Check(RemoveDirectory((target + L"\\child").c_str()) && RemoveDirectory(junction.c_str()), "copy junction cleanup");

  for (const std::wstring& destination : {source, source + L"\\mirror", base}) {
    ActionCopy overlap;
    AddBackupFolder(overlap.GetSourceFolders(), source);
    AddBackupFolder(overlap.GetDestinationFolders(), destination);
    Check(!overlap.StartAction(nullptr), "copy accepted equal or overlapping roots");
  }
  Check(!CEFile::IsExist((source + L"\\mirror").c_str()), "overlap preflight created target inside source");
  ActionCopy selected;
  AddBackupFolder(selected.GetSourceFolders(), source + L"\\payload.txt");
  AddBackupFolder(selected.GetDestinationFolders(), source + L"\\selected-backup");
  Check(selected.StartAction(nullptr) && ReadFixture(source + L"\\selected-backup\\payload.txt") == "authoritative payload",
        "safe selected-file copy to a child directory was rejected");
  ActionCopy alias;
  AddBackupFolder(alias.GetSourceFolders(), source + L"\\payload.txt");
  AddBackupFolder(alias.GetDestinationFolders(), source);
  Check(!alias.StartAction(nullptr), "selected file could replace its own source name");
  const std::wstring link = base + L"\\file-link";
  if (CreateSymbolicLink(link.c_str(), (external + L"\\keep.txt").c_str(), 0)) {
    ActionCopy link_copy;
    AddBackupFolder(link_copy.GetSourceFolders(), link);
    AddBackupFolder(link_copy.GetDestinationFolders(), base + L"\\link-output");
    const BOOL copied_link = link_copy.StartAction(nullptr);
    Check(ReadFixture(external + L"\\keep.txt") == "external unchanged", "file link copy modified its referent");
    if (copied_link) {
      Check(GetFileAttributes((base + L"\\link-output\\file-link").c_str()) & FILE_ATTRIBUTE_REPARSE_POINT,
            "file link copy followed the referent");
    } else {
      Check(!CEFile::IsExist((base + L"\\link-output\\file-link").c_str()), "failed link copy left an output");
    }
    Check(DeleteFile(link.c_str()), "file link fixture cleanup");
    std::cout << "file symbolic-link copy result: " << copied_link << " (privilege/provider dependent)\n";
  } else {
    std::cout << "file symbolic-link fixture unavailable on this host\n";
  }
  std::cout << "native Copy hardlinks, staged failures, streams, guarded targets, overlaps and selected-file mapping passed\n";
}

class ObservedSync : public ActionSync {
 public:

  std::function<void(Checkpoint, const std::wstring&)> observe_;

 protected:

  void OnCheckpoint(Checkpoint point, const std::wstring& path) override {
    if (observe_) {
      observe_(point, path);
    }
  }
};

void TestBoundedAndCancelledOperations() {
  Job waiting;
  std::atomic<bool> attempted(false), returned(false), accepted(false);
  std::thread waiter;
  bool cancelled_while_queued = false;
  {
    file_ops::Operation held(nullptr);
    Check(static_cast<bool>(held), "initial file-operation lease");
    waiter = std::thread([&] {
      attempted = true;
      file_ops::Operation queued(&waiting);
      accepted = static_cast<bool>(queued);
      returned = true;
    });
    while (!attempted)
      std::this_thread::yield();
    waiting.RequestCancel();
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(2);
    while (!returned && std::chrono::steady_clock::now() < deadline)
      std::this_thread::yield();
    cancelled_while_queued = returned;
  }
  waiter.join();
  Check(cancelled_while_queued && !accepted, "waiting operation ignored cancellation or acquired occupied lease");
  {
    Job archive_job;
    file_ops::Operation operation(&archive_job);
    const auto probe = file_ops::CancellationProbe();
    archive_job.RequestCancel();
    bool cancelled = false;
    std::thread compressor([&] {
      cancelled = probe();
    });
    compressor.join();
    Check(cancelled, "compressor thread lost captured cancellation context");
  }
  {
    file_ops::Operation retry(nullptr);
    Check(static_cast<bool>(retry), "cancelled lease blocked a later operation");
  }
  Schedule schedule;
  auto* pause = new ActionPause;
  pause->SetPause(10000);
  schedule.GetActions()->AddEntry(pause);
  JobsContainer jobs;
  for (size_t i = 0; i < JobsContainer::WorkerLimit(); ++i)
    Check(jobs.StartNew(&schedule), "bounded worker admission");
  Check(!jobs.StartNew(&schedule) && jobs.GetSize() == static_cast<int>(JobsContainer::WorkerLimit()), "worker budget exceeded");
  jobs.CancelAll();
  jobs.WaitForAll();
  jobs.FreeMemory();
  Check(jobs.GetSize() == 0, "cancelled jobs retained queue ownership");
  pause->SetPause(0);
  Check(jobs.StartNew(&schedule), "worker admission did not recover");
  jobs.WaitForAll();

  const std::wstring base =
      FixtureDirectory((L"cancelled-files-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  const file_ops::Checkpoint checkpoints[] = {file_ops::Checkpoint::scan_entry,
                                              file_ops::Checkpoint::temporary_name,
                                              file_ops::Checkpoint::copy_progress,
                                              file_ops::Checkpoint::temporary_copied,
                                              file_ops::Checkpoint::before_prune,
                                              file_ops::Checkpoint::before_delete,
                                              file_ops::Checkpoint::directory_unlocked};
  for (size_t i = 0; i < _countof(checkpoints); ++i) {
    const std::wstring root = base + L"\\" + std::to_wstring(i), source = root + L"\\source", target = root + L"\\target";
    Check(CEFile::CreateFolder(source.c_str()) && CEFile::CreateFolder(target.c_str()), "cancel fixture directories");
    WriteFixture(source + L"\\data.txt", "new source data");
    WriteFixture(target + L"\\data.txt", "old backup");
    Check(CreateDirectory((target + L"\\obsolete").c_str(), nullptr) || GetLastError() == ERROR_ALREADY_EXISTS,
          "cancel deletion directory");
    ObservedSync sync;
    Job job;
    AddBackupFolder(sync.GetSourceFolders(), source);
    AddBackupFolder(sync.GetDestinationFolders(), target);
    sync.observe_ = [&](file_ops::Checkpoint point, const std::wstring&) {
      if (point == checkpoints[i])
        job.RequestCancel();
    };
    const FILETIME progress = sync.GetTimeOfLastBackup();
    Check(!sync.StartAction(&job) && job.IsCancelled() && BackupTicks(progress) == BackupTicks(sync.GetTimeOfLastBackup()) &&
              CEFile::IsExist((target + L"\\obsolete").c_str()) && ReadFixture(source + L"\\data.txt") == "new source data",
          "cancelled mirror advanced progress or pruned target");
    if (i < 4)
      Check(ReadFixture(target + L"\\data.txt") == "old backup", "cancelled copy published incomplete output");
    sync.observe_ = nullptr;
    Check(sync.StartAction(nullptr) && ReadFixture(target + L"\\data.txt") == "new source data" &&
              !CEFile::IsExist((target + L"\\obsolete").c_str()),
          "cancelled mirror could not be retried");
  }
  const std::wstring deletion = base + L"\\delete";
  Check(CEFile::CreateFolder(deletion.c_str()), "cancelled Delete fixture");
  WriteFixture(deletion + L"\\keep.txt", "source must survive");
  Check(SetFileAttributes((deletion + L"\\keep.txt").c_str(), FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN), "cancelled attributes");
  ObservedDelete remove;
  Job removing;
  AddBackupFolder(remove.GetSourceFolders(), deletion);
  remove.observe_ = [&](file_ops::Checkpoint point, const std::wstring&) {
    if (point == file_ops::Checkpoint::before_disposition)
      removing.RequestCancel();
  };
  Check(!remove.StartAction(&removing) && ReadFixture(deletion + L"\\keep.txt") == "source must survive" &&
            (GetFileAttributes((deletion + L"\\keep.txt").c_str()) & (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN)) ==
                (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN),
        "cancelled Delete changed source or lost attributes");
  std::cout << "bounded worker admission, cancelled leases/scans/copies/pruning, ownership and retry passed\n";
}

void TestFileResourceBudgets() {
  const std::wstring base =
      FixtureDirectory((L"resource-budget-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  const std::wstring source = base + L"\\source", target = base + L"\\target";
  Check(CEFile::CreateFolder(source.c_str()) && CEFile::CreateFolder(target.c_str()), "resource fixture roots");
  WriteFixture(source + L"\\file.txt", "stream source");
  WriteFixture(target + L"\\retain.txt", "retain on resource failure");
  for (int i = 0; i < 32; ++i)
    Check(CreateDirectory((source + L"\\dir-" + std::to_wstring(i)).c_str(), nullptr) || GetLastError() == ERROR_ALREADY_EXISTS,
          "resource directory fixture");
  ActionSync sync;
  AddBackupFolder(sync.GetSourceFolders(), source);
  AddBackupFolder(sync.GetDestinationFolders(), target);
  {
    file_ops::DirectoryBudget budget(12);
    const FILETIME progress = sync.GetTimeOfLastBackup();
    Check(!sync.StartAction(nullptr) && ReadFixture(target + L"\\retain.txt") == "retain on resource failure" &&
              !CEFile::IsExist((target + L"\\file.txt").c_str()) && BackupTicks(progress) == BackupTicks(sync.GetTimeOfLastBackup()),
          "guard exhaustion mutated backup or advanced progress");
    const auto usage = file_ops::GetResourceUsage();
    Check(usage.directory_limit_exceeded && usage.directory_handles == 0 && usage.peak_directory_handles <= 12,
          "directory guard budget leaked or was exceeded");
  }
  Check(sync.StartAction(nullptr), "directory budget failure did not recover");
  for (int i = 0; i < 24; ++i)
    WriteFixture(source + L"\\file.txt:stream-" + std::to_wstring(i), std::to_string(i));
  WriteFixture(source + L"\\file.txt:empty", "");
  Check(SetFileAttributes((source + L"\\file.txt").c_str(), FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN), "readonly stream source");
  ObservedCopy copy;
  AddBackupFolder(copy.GetSourceFolders(), source);
  const std::wstring copied = base + L"\\copied";
  AddBackupFolder(copy.GetDestinationFolders(), copied);
  Check(copy.StartAction(nullptr), "bounded stream copy failed");
  const auto usage = file_ops::GetResourceUsage();
  Check(usage.directory_handles == 0 && usage.copy_stream_handles == 0 && usage.peak_copy_stream_handles == 1,
        "copy retained completed alternate stream handles");
  for (int i = 0; i < 24; ++i)
    Check(ReadFixture(copied + L"\\file.txt:stream-" + std::to_wstring(i)) == std::to_string(i), "bounded stream copy lost data");
  Check(ReadFixture(copied + L"\\file.txt:empty").empty(), "empty alternate stream lost");
  Check(SetFileAttributes((copied + L"\\file.txt").c_str(), FILE_ATTRIBUTE_NORMAL), "resource failure target attributes");
  WriteFixture(copied + L"\\file.txt", "previous backup");
  copy.observe_ = [](file_ops::Checkpoint point, const std::wstring&) {
    if (point == file_ops::Checkpoint::copy_progress)
      throw std::bad_alloc();
  };
  Check(!copy.StartAction(nullptr) && ReadFixture(copied + L"\\file.txt") == "previous backup" &&
            file_ops::GetResourceUsage().copy_stream_handles == 0 && file_ops::GetResourceUsage().directory_handles == 0,
        "stream allocation failure damaged old output or leaked handles");
  std::cout << "guard budget failure/recovery and 25 alternate streams with one retained stream handle passed\n";
}

int enumeration_calls = 0;
DWORD enumeration_failure = ERROR_INVALID_PARAMETER;

HANDLE WINAPI
FallbackEnumeration(LPCWSTR pattern, FINDEX_INFO_LEVELS level, LPVOID data, FINDEX_SEARCH_OPS search, LPVOID filter, DWORD flags) {
  ++enumeration_calls;
  if (level != FindExInfoStandard || flags) {
    SetLastError(enumeration_failure);
    return INVALID_HANDLE_VALUE;
  }
  return FindFirstFileExW(pattern, level, data, search, filter, flags);
}

std::set<std::wstring, file_ops::PathLess> EnumerateFixture(const std::wstring& pattern, bool fast) {
  std::set<std::wstring, file_ops::PathLess> names;
  WIN32_FIND_DATA data = {};
  const HANDLE find = file_ops::FindFirst(pattern.c_str(), &data, fast);
  if (find == INVALID_HANDLE_VALUE) {
    Check(GetLastError() == ERROR_FILE_NOT_FOUND, "enumeration fixture failed");
    return names;
  }
  do {
    if (!CEFile::IsDots(data.cFileName))
      names.insert(data.cFileName);
  } while (FindNextFile(find, &data));
  const DWORD error = GetLastError();
  FindClose(find);
  Check(error == ERROR_NO_MORE_FILES, "enumeration error mistaken for EOF");
  return names;
}

void TestFastEnumeration() {
  const std::wstring base =
      FixtureDirectory((L"enumeration-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  for (int i = 0; i < 96; ++i)
    WriteFixture(base + L"\\long file name-" + std::to_wstring(i) + L".txt", "fixture");
  WriteFixture(base + L"\\\u4f60\u597d-\u0414\u0430\u043d\u043d\u044b\u0435.txt", "unicode");
  WriteFixture(base + L"\\CASE.bin", "case insensitive lookup");
  const auto standard = EnumerateFixture(base + L"\\*", false);
  Check(standard == EnumerateFixture(base + L"\\*", true) && standard.size() == 98, "fast enumeration changed names/scope");
  Check(EnumerateFixture(base + L"\\*.txt", true).size() == 97 && EnumerateFixture(base + L"\\case.BIN", true).size() == 1 &&
            EnumerateFixture(base + L"\\missing-*", true).empty(),
        "fast enumeration mask/case/empty semantics");
  WIN32_FIND_DATA data = {};
  const DWORD failures[] = {ERROR_INVALID_PARAMETER, ERROR_NOT_SUPPORTED, ERROR_CALL_NOT_IMPLEMENTED, ERROR_INVALID_FUNCTION};
  for (DWORD failure : failures) {
    enumeration_calls = 0;
    enumeration_failure = failure;
    const HANDLE find = file_ops::FindFirst((base + L"\\*").c_str(), &data, true, FallbackEnumeration);
    Check(find != INVALID_HANDLE_VALUE && enumeration_calls == 3, "unsupported enumeration did not fall back to Vista level");
    FindClose(find);
  }
  enumeration_calls = 0;
  enumeration_failure = ERROR_ACCESS_DENIED;
  Check(file_ops::FindFirst((base + L"\\*").c_str(), &data, true, FallbackEnumeration) == INVALID_HANDLE_VALUE &&
            GetLastError() == ERROR_ACCESS_DENIED && enumeration_calls == 1,
        "enumeration hid an access failure");
  const auto start = std::chrono::steady_clock::now();
  const auto first = EnumerateFixture(base + L"\\*", true);
  const auto observed = std::chrono::steady_clock::now();
  for (int i = 0; i < 64; ++i)
    Check(EnumerateFixture(base + L"\\*", false) == first, "standard enumeration benchmark scope");
  const auto ordinary = std::chrono::steady_clock::now();
  for (int i = 0; i < 64; ++i)
    Check(EnumerateFixture(base + L"\\*", true) == first, "fast enumeration benchmark scope");
  const auto fast = std::chrono::steady_clock::now();
  std::cout << "enumeration 98 entries: observed " << std::chrono::duration_cast<std::chrono::microseconds>(observed - start).count()
            << " us; 64 warm standard/fast passes " << std::chrono::duration_cast<std::chrono::microseconds>(ordinary - observed).count()
            << "/" << std::chrono::duration_cast<std::chrono::microseconds>(fast - ordinary).count() << " us\n";
  std::cout << "fast enumeration masks, Unicode/case, unsupported flags/levels and access errors passed\n";
}

void TestCompactManifest() {
  const std::wstring base =
      FixtureDirectory((L"compact-manifest-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  const std::wstring source = base + L"\\source", target = base + L"\\target";
  Check(CEFile::CreateFolder(source.c_str()), "compact manifest source");
  for (int i = 0; i < 160; ++i)
    WriteFixture(source + L"\\file-" + std::to_wstring(i), "fixture");
  ObservedSync sync;
  AddBackupFolder(sync.GetSourceFolders(), source);
  AddBackupFolder(sync.GetDestinationFolders(), target);
  const auto start = std::chrono::steady_clock::now();
  Check(sync.StartAction(nullptr), "compact manifest first copy");
  const auto copied = std::chrono::steady_clock::now();
  Check(sync.StartAction(nullptr), "compact manifest unchanged copy");
  const auto unchanged = std::chrono::steady_clock::now();
  const auto stats = sync.GetScanStatistics();
  Check(stats.record_bytes < sizeof(WIN32_FIND_DATA) && stats.retained_records == 320 && stats.verified_records == 160 &&
            stats.metadata_reads == 480,
        "manifest retained a third tree or lost scan verification");
  std::cout << "manifest record bytes: previous " << sizeof(WIN32_FIND_DATA) + sizeof(BY_HANDLE_FILE_INFORMATION) << ", compact "
            << stats.record_bytes << "; 160-file copy " << std::chrono::duration_cast<std::chrono::milliseconds>(copied - start).count()
            << " ms, unchanged " << std::chrono::duration_cast<std::chrono::milliseconds>(unchanged - copied).count() << " ms\n";
  sync.observe_ = [&](ActionSync::Checkpoint point, const std::wstring&) {
    if (point == ActionSync::Checkpoint::before_prune)
      WriteFixture(source + L"\\file-159", "changed source after copy");
  };
  const FILETIME before = sync.GetTimeOfLastBackup();
  Check(!sync.StartAction(nullptr) && BackupTicks(before) == BackupTicks(sync.GetTimeOfLastBackup()),
        "candidate-free mirror skipped source revalidation");

  const std::wstring sizes = base + L"\\sizes";
  Check(CEFile::CreateFolder(sizes.c_str()), "large size fixture directory");
  const HANDLE file = CreateFile((sizes + L"\\large.bin").c_str(), GENERIC_WRITE, 0, nullptr, CREATE_ALWAYS, 0, nullptr);
  Check(file != INVALID_HANDLE_VALUE, "large sparse file fixture");
  DWORD returned = 0;
  LARGE_INTEGER length;
  length.QuadPart = (5ULL << 30) + 17;
  const BOOL sized = DeviceIoControl(file, FSCTL_SET_SPARSE, nullptr, 0, nullptr, 0, &returned, nullptr) &&
                     SetFilePointerEx(file, length, nullptr, FILE_BEGIN) && SetEndOfFile(file);
  CloseHandle(file);
  Check(sized, "large sparse file size");
  WriteFixture(sizes + L"\\small.bin", "abc");
  FilesFolder folder(sizes.c_str());
  ItemsContainer items;
  Check(items.AddFolder(&folder, TRUE) && items.GetFilesSize() == static_cast<DWORD64>(length.QuadPart) + 3 &&
            items.GetMostHighSize() == static_cast<DWORD64>(length.QuadPart),
        "enumerated file sizes lost or truncated");
  std::cout << "compact manifests, candidate-free revalidation and 64-bit file-size estimates passed\n";
}

void BenchmarkManifestContainers() {
  std::vector<std::wstring> keys;
  for (int i = 0; i < 4000; ++i)
    keys.push_back(L"nested\\file-" + std::to_wstring(i));
  file_ops::PathLess less;
  const auto start = std::chrono::steady_clock::now();
  std::map<std::wstring, BY_HANDLE_FILE_INFORMATION, file_ops::PathLess> ordered;
  for (auto i = keys.rbegin(); i != keys.rend(); ++i)
    ordered.emplace(*i, BY_HANDLE_FILE_INFORMATION());
  const auto mapped = std::chrono::steady_clock::now();
  std::vector<std::wstring> sorted(keys);
  std::sort(sorted.begin(), sorted.end(), less);
  const auto contiguous = std::chrono::steady_clock::now();
  volatile size_t consumed = 0;
  for (int pass = 0; pass < 8; ++pass)
    for (const auto& key : keys)
      consumed += ordered.count(key);
  const auto map_lookup = std::chrono::steady_clock::now();
  for (int pass = 0; pass < 8; ++pass)
    for (const auto& key : keys) {
      auto found = std::lower_bound(sorted.begin(), sorted.end(), key, less);
      consumed += found != sorted.end() && !less(key, *found);
    }
  const auto vector_lookup = std::chrono::steady_clock::now();
  Check(consumed == 64000, "manifest container benchmark correctness");
  std::cout << "manifest map/sorted-vector (4000 keys): build "
            << std::chrono::duration_cast<std::chrono::microseconds>(mapped - start).count() << "/"
            << std::chrono::duration_cast<std::chrono::microseconds>(contiguous - mapped).count() << " us, lookup "
            << std::chrono::duration_cast<std::chrono::microseconds>(map_lookup - contiguous).count() << "/"
            << std::chrono::duration_cast<std::chrono::microseconds>(vector_lookup - map_lookup).count() << " us\n";
}

void TestSyncFileOwnership() {
  const std::wstring base =
      FixtureDirectory((L"sync-ownership-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  const FILETIME baseline = BackupTime(132000000000000000ULL);
  for (int scenario = 0; scenario < 4; ++scenario) {
    const std::wstring root = base + L"\\" + std::to_wstring(scenario);
    const std::wstring source = root + L"\\source", target = root + L"\\target";
    Check(CEFile::CreateFolder(source.c_str()) && CEFile::CreateFolder(target.c_str()), "ownership directories");
    WriteFixture(source + L"\\a.txt", "copy this content");
    WriteFixture(source + L"\\z.txt", "source peer must survive");
    WriteFixture(target + L"\\a.txt", "previous target");
    WriteFixture(target + L"\\extra.txt", "retain on failure");
    ObservedSync sync;
    AddBackupFolder(sync.GetSourceFolders(), source);
    AddBackupFolder(sync.GetDestinationFolders(), target);
    sync.SetOptionOnlyNewAndModified(FALSE);
    sync.SetReplaceReadOnly(TRUE);
    SeedBackupProgress(&sync, baseline);
    bool visited = false;
    std::wstring substituted;
    sync.observe_ = [&](ActionSync::Checkpoint point, const std::wstring& path) {
      if (visited) {
        return;
      }
      if ((scenario == 0 && point == ActionSync::Checkpoint::temporary_name) ||
          ((scenario == 1 || scenario == 3) && point == ActionSync::Checkpoint::temporary_copied)) {
        visited = true;
        substituted = path;
        if (scenario == 3) {
          throw std::runtime_error("injected sync interruption");
        }
        if (scenario == 1) {
          Check(DeleteFile(path.c_str()), "replace completed temporary file");
        }
        // Strong directory guards already prevent hard-link insertion on NTFS.
        // Ordinary file creation/deletion remains possible and must also be safe.
        Check(!CreateHardLink(path.c_str(), (source + L"\\z.txt").c_str(), nullptr), "directory guard allowed hardlink insertion");
        WriteFixture(path, "foreign temporary must survive");
      } else if (scenario == 2 && point == ActionSync::Checkpoint::target_opened && path == target + L"\\a.txt") {
        visited = true;
        Check(DeleteFile(path.c_str()), "replace target after opening");
        Check(SetFileAttributes((source + L"\\z.txt").c_str(), FILE_ATTRIBUTE_READONLY), "peer read-only fixture");
        Check(!CreateHardLink(path.c_str(), (source + L"\\z.txt").c_str(), nullptr), "target guard allowed hardlink insertion");
        WriteFixture(path, "foreign target must survive");
        Check(SetFileAttributes(path.c_str(), FILE_ATTRIBUTE_READONLY), "foreign target attributes");
      }
    };
    bool completed = false;
    bool interrupted = false;
    try {
      completed = sync.StartAction(nullptr) != FALSE;
    } catch (const std::runtime_error&) {
      if (scenario != 3) {
        throw;
      }
      interrupted = true;
    }
    Check(visited && !completed && interrupted == (scenario == 3),
          ("substitution/interruption did not fail safely: " + std::to_string(scenario)).c_str());
    Check(ReadFixture(source + L"\\a.txt") == "copy this content" && ReadFixture(source + L"\\z.txt") == "source peer must survive",
          "sync mutated a source through a substituted name");
    Check(ReadFixture(target + L"\\extra.txt") == "retain on failure", "unsafe copy pruned extras");
    CheckUnchangedProgress(&sync, baseline);
    if (scenario == 2) {
      Check(GetFileAttributes((source + L"\\z.txt").c_str()) & FILE_ATTRIBUTE_READONLY,
            "failure restoration changed substituted source attributes");
      Check((GetFileAttributes((target + L"\\a.txt").c_str()) & FILE_ATTRIBUTE_READONLY) &&
                ReadFixture(target + L"\\a.txt") == "foreign target must survive",
            "failure restoration mutated a foreign target");
      Check(SetFileAttributes((source + L"\\z.txt").c_str(), FILE_ATTRIBUTE_NORMAL), "restore fixture attributes");
    } else {
      Check(ReadFixture(target + L"\\a.txt") == "previous target", "unsafe temporary replaced target");
      Check(scenario != 3 || !CEFile::IsExist(substituted.c_str()), "interrupted copy leaked owned temporary");
      Check(scenario == 3 || ReadFixture(substituted) == "foreign temporary must survive", "sync modified an unowned temporary name");
    }
  }
  const std::wstring source = base + L"\\streams-source", target = base + L"\\streams-target";
  Check(CEFile::CreateFolder(source.c_str()), "stream source fixture");
  WriteFixture(source + L"\\data.txt", "ordinary content");
  WriteFixture(source + L"\\empty.txt", "");
  WriteFixture(source + L"\\data.txt:details", "alternate content");
  Check(SetFileAttributes((source + L"\\data.txt").c_str(), FILE_ATTRIBUTE_READONLY), "read-only source fixture");
  ActionSync sync;
  AddBackupFolder(sync.GetSourceFolders(), source);
  AddBackupFolder(sync.GetDestinationFolders(), target);
  Check(sync.StartAction(nullptr) && ReadFixture(target + L"\\data.txt:details") == "alternate content" &&
            ReadFixture(target + L"\\empty.txt").empty() && (GetFileAttributes((target + L"\\data.txt").c_str()) & FILE_ATTRIBUTE_READONLY),
        "owned native copy lost streams or read-only metadata");
  sync.SetReplaceReadOnly(TRUE);
  sync.SetOptionOnlyNewAndModified(FALSE);
  const HANDLE locked =
      CreateFile((target + L"\\data.txt").c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
  Check(locked != INVALID_HANDLE_VALUE, "read-only target lock fixture");
  const BOOL replaced = sync.StartAction(nullptr);
  CloseHandle(locked);
  Check(!replaced && (GetFileAttributes((target + L"\\data.txt").c_str()) & FILE_ATTRIBUTE_READONLY) &&
            ReadFixture(target + L"\\data.txt:details") == "alternate content",
        "failed rename lost original attributes/streams");
  std::cout << "sync temporary/target substitution, exception cleanup, source attributes and alternate streams passed\n";
}

void TestSyncPruningSafety() {
  const std::wstring base =
      FixtureDirectory((L"sync-pruning-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  const FILETIME baseline = BackupTime(132000000000000000ULL);
  for (int scenario = 0; scenario < 11; ++scenario) {
    const std::wstring source = base + L"\\" + std::to_wstring(scenario) + L"\\source";
    const std::wstring target = base + L"\\" + std::to_wstring(scenario) + L"\\target";
    Check(CEFile::CreateFolder(source.c_str()) && CEFile::CreateFolder(target.c_str()), "pruning fixture directories");
    WriteFixture(source + L"\\a.txt", "source data");
    if (scenario == 9) {
      WriteFixture(source + L"\\z.txt", "not yet copied");
    }
    WriteFixture(target + L"\\m-extra.txt", "old target must survive");
    if (scenario == 4 || scenario == 8) {
      Check(CEFile::CreateFolder((target + L"\\z-extra").c_str()), "extra directory fixture");
    } else {
      WriteFixture(target + L"\\z-extra", "old extra");
    }
    ObservedSync sync;
    AddBackupFolder(sync.GetSourceFolders(), source);
    AddBackupFolder(sync.GetDestinationFolders(), target);
    if (scenario == 10) {
      auto* mask = new Filter;
      mask->SetAlias(L"*.tmp");
      static_cast<FilesFolder*>(sync.GetSourceFolders()->GetEntry(0))->GetFilters()->AddEntry(mask);
    }
    SeedBackupProgress(&sync, baseline);
    bool visited = false;
    sync.observe_ = [&](ActionSync::Checkpoint point, const std::wstring& path) {
      if (visited) {
        return;
      }
      if (point == ActionSync::Checkpoint::before_prune && (scenario == 0 || scenario == 1 || scenario == 6 || scenario == 10)) {
        visited = true;
        if (scenario == 0) {
          WriteFixture(source + L"\\z-extra", "new source counterpart");
        } else if (scenario == 1) {
          WriteFixture(source + L"\\a.txt", "source changed after copying");
        } else if (scenario == 6) {
          Check(DeleteFile((source + L"\\a.txt").c_str()), "source replacement after copying");
          WriteFixture(source + L"\\a.txt", "replacement source");
        } else {
          WriteFixture(source + L"\\excluded.tmp", "scope changed during copy");
        }
      } else if (point == ActionSync::Checkpoint::before_delete && path == target + L"\\z-extra" &&
                 (scenario == 2 || scenario == 3 || scenario == 5)) {
        visited = true;
        if (scenario == 2) {
          Check(DeleteFile(path.c_str()), "stale target removal");
          WriteFixture(path, "replacement target must survive");
        } else if (scenario == 3) {
          WriteFixture(source + L"\\z-extra", "source arrived during pruning");
        } else if (scenario == 5) {
          WriteFixture(path, "target modified in place after enumeration");
        }
      } else if (point == ActionSync::Checkpoint::directory_unlocked && scenario == 4) {
        visited = true;
        Check(RemoveDirectory(path.c_str()) && CreateDirectory(path.c_str(), nullptr), "stale target directory replacement");
      } else if ((point == ActionSync::Checkpoint::target_opened && scenario == 7 && path == target + L"\\z-extra") ||
                 (point == ActionSync::Checkpoint::directory_unlocked && scenario == 8)) {
        visited = true;
        WriteFixture(source + L"\\z-extra", "counterpart arrived immediately before deletion");
      } else if (point == ActionSync::Checkpoint::temporary_name && scenario == 9) {
        visited = true;
        WriteFixture(source + L"\\z.txt", "changed before opening the next source file");
      }
    };
    Check(!sync.StartAction(nullptr) && visited, ("stale sync namespace was accepted: " + std::to_string(scenario)).c_str());
    Check(ReadFixture(target + L"\\m-extra.txt") == "old target must survive" && CEFile::IsExist((target + L"\\z-extra").c_str()),
          "stale manifest pruned target data");
    CheckUnchangedProgress(&sync, baseline);
    if (scenario == 2) {
      Check(ReadFixture(target + L"\\z-extra") == "replacement target must survive", "pruning changed substituted target data");
    }
  }
  std::cout << "sync source changes, late counterparts and stale target file/directory deletion passed\n";
  const std::wstring source = base + L"\\hardlink-source", target = base + L"\\hardlink-target";
  Check(CEFile::CreateFolder(source.c_str()) && CEFile::CreateFolder(target.c_str()), "equal metadata hardlink directories");
  WriteFixture(source + L"\\same.txt", "source must remain independent");
  Check(CreateHardLink((target + L"\\same.txt").c_str(), (source + L"\\same.txt").c_str(), nullptr), "same source/target hardlink fixture");
  ActionSync sync;
  AddBackupFolder(sync.GetSourceFolders(), source);
  AddBackupFolder(sync.GetDestinationFolders(), target);
  SeedBackupProgress(&sync, baseline);
  Check(sync.StartAction(nullptr), "equal-metadata target hardlink could not be replaced");
  WriteFixture(target + L"\\same.txt", "subsequent target edit");
  Check(ReadFixture(source + L"\\same.txt") == "source must remain independent", "unchanged fast path retained a source/target hardlink");
}

class SyncEditor : public ActionSync {
 public:

  INT_PTR result_ = IDCANCEL;

 protected:

  INT_PTR RunEditor(ActionSync* draft) override {
    draft->SetDeleteExtra(FALSE);
    draft->SetAlias(L"edited sync");
    draft->GetSourceFolders()->GetEntry(0)->SetAlias(L"C:\\draft only");
    return result_;
  }
};

class HiddenSyncDialog : public ActionSyncDialog {
 public:

  explicit HiddenSyncDialog(ActionSync* action) : ActionSyncDialog(action) {
  }

  void Apply() {
    OnOK();
  }
};

class ProgressSyncEditor : public ActionSync {
 public:

  INT_PTR result_ = IDOK;
  std::function<void(ActionSync*)> edit_;

  EntryPointer GetNewCopy() override {
    return new ProgressSyncEditor(*this);
  }

 protected:

  INT_PTR RunEditor(ActionSync* draft) override {
    edit_(draft);
    return result_;
  }
};

class ProgressScheduleEditor : public Schedule {
 public:

  INT_PTR result_ = IDOK;
  std::function<void(Schedule*)> edit_;

 protected:

  INT_PTR RunEditor(Schedule* draft) override {
    edit_(draft);
    return result_;
  }
};

void TestSyncOptionsAndEditing() {
  const std::wstring base =
      FixtureDirectory((L"sync-options-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  const std::wstring source = base + L"\\source", target = base + L"\\target";
  const FILETIME baseline = BackupTime(132000000000000000ULL);
  Check(CEFile::CreateFolder(source.c_str()) && CEFile::CreateFolder(target.c_str()), "sync option directories");
  WriteFixture(source + L"\\same.txt", "alpha");
  for (int scenario = 0; scenario < 4; ++scenario) {
    WriteFixture(target + L"\\same.txt", "other");
    WIN32_FILE_ATTRIBUTE_DATA metadata = {};
    Check(GetFileAttributesEx((source + L"\\same.txt").c_str(), GetFileExInfoStandard, &metadata), "option source metadata");
    const HANDLE file = CreateFile(
        (target + L"\\same.txt").c_str(), FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ | FILE_SHARE_WRITE, nullptr, OPEN_EXISTING, 0, nullptr);
    Check(file != INVALID_HANDLE_VALUE && SetFileTime(file, nullptr, nullptr, &metadata.ftLastWriteTime), "equal time option fixture");
    CloseHandle(file);
    ActionSync sync;
    AddBackupFolder(sync.GetSourceFolders(), source);
    AddBackupFolder(sync.GetDestinationFolders(), target);
    if (scenario != 0) {
      SeedBackupProgress(&sync, baseline);
    }
    if (scenario == 1) {
      sync.SetOptionCopyFullSourceEveryValue(2);
    } else if (scenario == 2) {
      sync.SetOptionCopyFullSourceEveryValue(1);
      sync.SetOptionCopyFullSourceEveryType(enTYPE_BACKUPS_DAYS);
    }
    Check(sync.StartAction(nullptr) && ReadFixture(target + L"\\same.txt") == (scenario == 3 ? "other" : "alpha"),
          "sync ignored full-copy decision or incremental metadata comparison");
    Check(sync.GetBackupsSinceFullSource() == (scenario == 3 ? 3u : 0u), "sync full-copy progress count");
  }

  ProgressSyncEditor action;
  AddBackupFolder(action.GetSourceFolders(), source);
  AddBackupFolder(action.GetDestinationFolders(), target);
  SeedBackupProgress(&action, baseline);
  ActionSync worker(action);
  worker.BindJobProgress(action);
  FILETIME completed = BackupTime(BackupTicks(baseline) + 10000000);
  FILETIME later = BackupTime(BackupTicks(completed) + 10000000);
  action.edit_ = [&](ActionSync* draft) {
    draft->SetAlias(L"accepted options");
    draft->SetDeleteExtra(FALSE);
    worker.UpdateValues(&completed);
  };
  Check(action.Edit() && BackupTicks(action.GetTimeOfLastBackup()) == BackupTicks(completed) && !action.GetDeleteExtra(),
        "accepted sync edit rolled back completed job progress");
  worker.UpdateValues(&later);
  Check(BackupTicks(action.GetTimeOfLastBackup()) == BackupTicks(later), "accepted sync edit detached existing job publication");
  action.result_ = IDCANCEL;
  action.edit_ = [&](ActionSync* draft) {
    draft->SetDeleteExtra(TRUE);
  };
  Check(!action.Edit() && !action.GetDeleteExtra() && BackupTicks(action.GetTimeOfLastBackup()) == BackupTicks(later),
        "cancelled sync edit changed options/progress");
  action.result_ = IDOK;
  action.edit_ = [&](ActionSync* draft) {
    draft->GetSourceFolders()->DeleteAll();
    draft->GetSourceFolders()->AddEntry(new ActionPause);
  };
  Check(!action.Edit() && action.HasSingleFolderPair(), "invalid accepted editor draft replaced live sync");
  ActionSync invalid;
  invalid.GetSourceFolders()->AddEntry(new ActionPause);
  AddBackupFolder(invalid.GetDestinationFolders(), target);
  picojson::object object;
  Check(!invalid.HasSingleFolderPair() && !invalid.Save(object) && !invalid.StartAction(nullptr), "non-folder sync source accepted");
  invalid.GetSourceFolders()->DeleteAll();
  AddBackupFolder(invalid.GetSourceFolders(), source);
  invalid.GetDestinationFolders()->DeleteAll();
  invalid.GetDestinationFolders()->AddEntry(new ActionPause);
  Check(!invalid.HasSingleFolderPair() && !invalid.Save(object) && !invalid.StartAction(nullptr), "non-folder sync target accepted");

  ProgressScheduleEditor schedule;
  schedule.GetActions()->AddEntry(new ActionPause);
  auto* original = new ProgressSyncEditor;
  auto* removed = new ActionSync;
  for (ActionSync* sync : {static_cast<ActionSync*>(original), removed}) {
    AddBackupFolder(sync->GetSourceFolders(), source);
    AddBackupFolder(sync->GetDestinationFolders(), target);
    SeedBackupProgress(sync, baseline);
    schedule.GetActions()->AddEntry(sync);
  }
  Job job;
  job.SetSchedule(&schedule);
  auto* job_actions = const_cast<ActionsContainer*>(job.GetActions());
  auto* first_worker = dynamic_cast<ActionSync*>(job_actions->GetEntry(1));
  auto* removed_worker = dynamic_cast<ActionSync*>(job_actions->GetEntry(2));
  Check(first_worker && removed_worker, "editor progress job fixture");
  original->edit_ = [&](ActionSync* draft) {
    draft->SetAlias(L"nested edit");
    draft->SetDeleteExtra(FALSE);
    first_worker->UpdateValues(&completed);
  };
  schedule.edit_ = [&](Schedule* draft) {
    auto* surviving = dynamic_cast<ProgressSyncEditor*>(draft->GetActions()->GetEntry(1));
    Check(surviving && surviving->Edit(), "nested sync edit fixture");
    CWnd host;
    Check(host.CreateEx(0, AfxRegisterWndClass(0), L"hidden action ordering", WS_OVERLAPPED, CRect(0, 0, 500, 400), nullptr, 0),
          "action ordering host");
    CEListCtrl list;
    Check(list.Create(WS_CHILD | LVS_REPORT, CRect(0, 0, 400, 300), &host, IDC_TEST_ACTION_ORDER_LIST), "action ordering list");
    draft->GetActions()->AddListCtrlColumns(&list);
    draft->GetActions()->AddItemsToListCtrl(&list);
    list.SetItemState(1, LVIS_SELECTED | LVIS_FOCUSED, LVIS_SELECTED | LVIS_FOCUSED);
    draft->GetActions()->MoveUpAction(&list);
    Check(draft->GetActions()->GetEntry(0) == surviving, "action reorder fixture");
    list.DestroyWindow();
    host.DestroyWindow();
    draft->GetActions()->DeleteEntry(draft->GetActions()->GetEntry(1));
    draft->GetActions()->DeleteEntry(draft->GetActions()->GetEntry(1));
    draft->GetActions()->AddEntry(surviving->GetNewCopy());
    draft->GetActions()->GetEntry(1)->SetAlias(L"new duplicate");
  };
  Check(schedule.Edit() && schedule.GetActions()->GetEntriesCount() == 2, "schedule progress editor commit");
  auto* surviving = dynamic_cast<ActionSync*>(schedule.GetActions()->GetEntry(0));
  auto* duplicate = dynamic_cast<ActionSync*>(schedule.GetActions()->GetEntry(1));
  Check(surviving && duplicate && !surviving->GetDeleteExtra() && BackupTicks(surviving->GetTimeOfLastBackup()) == BackupTicks(completed) &&
            BackupTicks(duplicate->GetTimeOfLastBackup()) == BackupTicks(baseline),
        "schedule edit rolled back live progress or bound a new duplicate");
  first_worker->UpdateValues(&later);
  removed_worker->UpdateValues(&later);
  Check(BackupTicks(surviving->GetTimeOfLastBackup()) == BackupTicks(later) &&
            BackupTicks(duplicate->GetTimeOfLastBackup()) == BackupTicks(baseline),
        "schedule edit detached surviving worker or redirected removed worker");
  schedule.result_ = IDCANCEL;
  FILETIME after_cancel = BackupTime(BackupTicks(later) + 10000000);
  schedule.edit_ = [&](Schedule* draft) {
    draft->GetActions()->DeleteAll();
    first_worker->UpdateValues(&after_cancel);
  };
  Check(!schedule.Edit() && schedule.GetActions()->GetEntriesCount() == 2 &&
            BackupTicks(surviving->GetTimeOfLastBackup()) == BackupTicks(after_cancel),
        "cancelled schedule edit lost worker completion");
  Schedule ordinary(schedule);
  FILETIME latest = BackupTime(BackupTicks(after_cancel) + 10000000);
  first_worker->UpdateValues(&latest);
  Check(BackupTicks(dynamic_cast<ActionSync*>(ordinary.GetActions()->GetEntry(0))->GetTimeOfLastBackup()) == BackupTicks(after_cancel),
        "ordinary schedule copy shares live progress");
  std::cout << "sync full-copy options, folder domains and live job progress across nested/accepted/cancelled edits passed\n";
}

void TestFileSync() {
  const std::wstring base =
      FixtureDirectory((L"sync-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  const std::wstring source = base + L"\\source";
  const std::wstring target = base + L"\\target";
  Check(CEFile::CreateFolder((source + L"\\nested\\empty").c_str()), "sync source directories");
  WriteFixture(source + L"\\file.txt", "authoritative source");
  WriteFixture(source + L"\\nested\\\u4f60\u597d.txt", "unicode file");
  ActionSync sync;
  AddBackupFolder(sync.GetSourceFolders(), source);
  AddBackupFolder(sync.GetDestinationFolders(), target);
  Check(sync.GetDeleteExtra() && sync.GetOptionOnlyNewAndModified() && sync.GetType() == TYPE_ACTION_SYNC, "sync defaults/type");
  Check(CString(sync.GetItemName()) == L"Sync files", "sync deletion prompt identifies the wrong action type");
  std::unique_ptr<Entry> named_copy(sync.GetNewCopy());
  Check(CString(named_copy->GetItemName()) == L"Sync files", "sync deep copy lost its action type name");
  Check(sync.StartAction(nullptr) && ReadFixture(target + L"\\file.txt") == "authoritative source" &&
            ReadFixture(target + L"\\nested\\\u4f60\u597d.txt") == "unicode file" &&
            (GetFileAttributes((target + L"\\nested\\empty").c_str()) & FILE_ATTRIBUTE_DIRECTORY),
        "first sync failed");
  WIN32_FILE_ATTRIBUTE_DATA before = {}, after = {};
  GetFileAttributesEx((target + L"\\file.txt").c_str(), GetFileExInfoStandard, &before);
  Check(sync.StartAction(nullptr), "repeat sync failed");
  GetFileAttributesEx((target + L"\\file.txt").c_str(), GetFileExInfoStandard, &after);
  Check(CompareFileTime(&before.ftLastWriteTime, &after.ftLastWriteTime) == 0, "unchanged sync rewrote time");
  WriteFixture(target + L"\\file.txt", "target edit must never propagate");
  WriteFixture(target + L"\\extra.txt", "extra");
  Check(CEFile::CreateFolder((target + L"\\obsolete\\empty").c_str()), "sync extra directory fixture");
  WriteFixture(target + L"\\obsolete\\old.txt", "old");
  Check(sync.StartAction(nullptr) && ReadFixture(source + L"\\file.txt") == "authoritative source" &&
            ReadFixture(target + L"\\file.txt") == "authoritative source" && !CEFile::IsExist((target + L"\\extra.txt").c_str()) &&
            !CEFile::IsExist((target + L"\\obsolete").c_str()),
        "mirror did not restore target/prune extras");
  Check(DeleteFile((source + L"\\nested\\\u4f60\u597d.txt").c_str()), "sync deletion fixture");
  WriteFixture(source + L"\\file.txt", "source update");
  Check(sync.StartAction(nullptr) && ReadFixture(target + L"\\file.txt") == "source update" &&
            !CEFile::IsExist((target + L"\\nested\\\u4f60\u597d.txt").c_str()),
        "source update/deletion did not mirror");
  sync.SetDeleteExtra(FALSE);
  WriteFixture(target + L"\\retain.txt", "retain");
  Check(sync.StartAction(nullptr) && ReadFixture(target + L"\\retain.txt") == "retain", "disabled deletion removed target-only file");
  sync.SetDeleteExtra(TRUE);

  // Read-only and locked source failures must retain the old target and progress
  // and suppress pruning, even when other copies succeeded in the same run.
  WriteFixture(source + L"\\file.txt", "changed source length");
  Check(SetFileAttributes((target + L"\\file.txt").c_str(), FILE_ATTRIBUTE_READONLY), "readonly sync target");
  const FILETIME progress = sync.GetTimeOfLastBackup();
  Check(!sync.StartAction(nullptr) && BackupTicks(sync.GetTimeOfLastBackup()) == BackupTicks(progress) &&
            ReadFixture(target + L"\\retain.txt") == "retain",
        "readonly failure advanced sync/pruned extras");
  sync.SetReplaceReadOnly(TRUE);
  Check(sync.StartAction(nullptr) && ReadFixture(target + L"\\file.txt") == "changed source length", "readonly replacement option failed");
  WriteFixture(target + L"\\readonly-extra.txt", "remove readonly");
  Check(SetFileAttributes((target + L"\\readonly-extra.txt").c_str(), FILE_ATTRIBUTE_READONLY), "readonly extra fixture");
  Check(sync.StartAction(nullptr) && !CEFile::IsExist((target + L"\\readonly-extra.txt").c_str()), "readonly deletion option failed");
  WriteFixture(source + L"\\locked.txt", "locked source");
  WriteFixture(target + L"\\keep-on-failure.txt", "old target retained");
  const HANDLE locked = CreateFile((source + L"\\locked.txt").c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
  Check(locked != INVALID_HANDLE_VALUE, "locked sync source fixture");
  const BOOL copied = sync.StartAction(nullptr);
  CloseHandle(locked);
  Check(!copied && CEFile::IsExist((target + L"\\keep-on-failure.txt").c_str()), "incomplete sync pruned target");
  Check(sync.StartAction(nullptr), "sync retry failed");

  // Replacing a target hard link must unlink that name, never write into its
  // source-side peer through the link.
  WriteFixture(source + L"\\peer.txt", "source peer must stay");
  Check(DeleteFile((target + L"\\file.txt").c_str()) &&
            CreateHardLink((target + L"\\file.txt").c_str(), (source + L"\\peer.txt").c_str(), nullptr),
        "sync hardlink fixture");
  Check(sync.StartAction(nullptr) && ReadFixture(source + L"\\peer.txt") == "source peer must stay" &&
            ReadFixture(target + L"\\file.txt") == "changed source length",
        "target hard link modified source");
  WriteFixture(target + L"\\file.txt", std::string(ReadFixture(source + L"\\file.txt").size(), 'x'));
  WIN32_FIND_DATA source_status = {};
  Check(CEFile::GetStatus((source + L"\\file.txt").c_str(), &source_status), "force sync metadata");
  const HANDLE time_file = CreateFile((target + L"\\file.txt").c_str(), FILE_WRITE_ATTRIBUTES, 0, nullptr, OPEN_EXISTING, 0, nullptr);
  Check(time_file != INVALID_HANDLE_VALUE && SetFileTime(time_file, nullptr, nullptr, &source_status.ftLastWriteTime),
        "same-time target edit");
  CloseHandle(time_file);
  sync.SetOptionOnlyNewAndModified(FALSE);
  const BOOL forced = sync.StartAction(nullptr);
  const DWORD force_error = GetLastError();
  Check(forced != FALSE, ("force sync failed, win32 error " + std::to_string(force_error)).c_str());
  Check(ReadFixture(target + L"\\file.txt") == "changed source length", "force sync skipped equal metadata");
  sync.SetOptionOnlyNewAndModified(TRUE);
  WriteFixture(source + L"\\file.txt", "locked destination replacement");
  const HANDLE target_lock =
      CreateFile((target + L"\\file.txt").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
  Check(target_lock != INVALID_HANDLE_VALUE, "locked destination fixture");
  const BOOL replaced_locked = sync.StartAction(nullptr);
  CloseHandle(target_lock);
  Check(!replaced_locked && ReadFixture(target + L"\\file.txt") == "changed source length", "failed replacement damaged original target");
  WriteFixture(source + L"\\file.txt", "changed source length");

  auto* settings = static_cast<FilesFolder*>(sync.GetSourceFolders()->GetEntry(0));
  auto* mask = new Filter;
  mask->SetAlias(L"*.tmp");
  settings->GetFilters()->AddEntry(mask);
  WriteFixture(source + L"\\excluded.tmp", "source excluded");
  WriteFixture(target + L"\\excluded.tmp", "target excluded");
  Check(CEFile::CreateFolder((target + L"\\preserve").c_str()), "excluded child parent");
  WriteFixture(target + L"\\preserve\\excluded.tmp", "excluded target only");
  WriteFixture(target + L"\\preserve\\delete.txt", "eligible target only");
  Check(sync.StartAction(nullptr) && ReadFixture(target + L"\\excluded.tmp") == "target excluded" &&
            ReadFixture(target + L"\\preserve\\excluded.tmp") == "excluded target only" &&
            !CEFile::IsExist((target + L"\\preserve\\delete.txt").c_str()),
        "sync filters lost excluded files or failed scoped deletion");
  settings->SetSubFolders(FALSE);
  WriteFixture(source + L"\\nested\\scoped.txt", "outside scope");
  WriteFixture(target + L"\\nested\\target-only.txt", "outside target scope");
  Check(sync.StartAction(nullptr) && !CEFile::IsExist((target + L"\\nested\\scoped.txt").c_str()) &&
            ReadFixture(target + L"\\nested\\target-only.txt") == "outside target scope",
        "nonrecursive sync touched subtrees");
  settings->SetSubFolders(TRUE);

  std::unique_ptr<Entry> clone(sync.GetNewCopy());
  auto* copy = dynamic_cast<ActionSync*>(clone.get());
  Check(copy && copy->GetDeleteExtra() && copy->GetReplaceReadOnly(), "sync copy lost options");
  copy->GetSourceFolders()->GetEntry(0)->SetAlias(L"C:\\independent");
  Check(CString(sync.GetSourceFolders()->GetEntry(0)->GetAlias()) == source.c_str(), "sync folders shallow copied");
  ActionsContainer actions, loaded;
  std::unique_ptr<Entry> factory(actions.GetNew(TYPE_ACTION_SYNC));
  Check(dynamic_cast<ActionSync*>(factory.get()) != nullptr, "sync factory registration");
  actions.AddEntry(sync.GetNewCopy());
  picojson::object object;
  Check(actions.Save(object, "actions") && loaded.Load(object, "actions") && loaded.GetEntry(0)->GetType() == TYPE_ACTION_SYNC,
        "sync JSON round trip");
  ActionSync invalid;
  Check(!invalid.StartAction(nullptr) && !invalid.Save(object), "unconfigured sync accepted");
  picojson::object valid;
  Check(sync.Save(valid), "sync fixture save");
  picojson::object malformed(valid);
  malformed["sync_delete_extra"] = picojson::value("not a boolean");
  Check(!invalid.Load(malformed), "malformed sync options accepted");
  malformed = valid;
  malformed["source_folders"].get<picojson::array>().push_back(malformed["source_folders"].get<picojson::array>()[0]);
  Check(!invalid.Load(malformed), "multiple sync sources loaded");
  AddBackupFolder(sync.GetSourceFolders(), source);
  Check(!sync.StartAction(nullptr) && !sync.Save(object), "multiple sync sources executed/saved");
  sync.GetSourceFolders()->DeleteEntry(sync.GetSourceFolders()->GetEntry(1));
  AddBackupFolder(sync.GetDestinationFolders(), target);
  Check(!sync.StartAction(nullptr), "multiple sync targets accepted");
  sync.GetDestinationFolders()->DeleteEntry(sync.GetDestinationFolders()->GetEntry(1));

  auto* target_folder = sync.GetDestinationFolders()->GetEntry(0);
  target_folder->SetAlias(source.c_str());
  Check(!sync.StartAction(nullptr), "equal sync roots accepted");
  target_folder->SetAlias((source + L"\\overlap").c_str());
  Check(!sync.StartAction(nullptr) && !CEFile::IsExist((source + L"\\overlap").c_str()), "nested target was created inside source");
  target_folder->SetAlias(base.c_str());
  Check(!sync.StartAction(nullptr) && ReadFixture(source + L"\\file.txt") == "changed source length", "source-inside-target accepted");
  wchar_t short_path[MAX_PATH] = {};
  if (GetShortPathName(source.c_str(), short_path, MAX_PATH)) {
    target_folder->SetAlias(short_path);
    Check(!sync.StartAction(nullptr), "aliased roots accepted");
  }
  target_folder->SetAlias(target.c_str());
  settings->SetAlias((base + L"\\missing").c_str());
  Check(!sync.StartAction(nullptr) && CEFile::IsExist((target + L"\\file.txt").c_str()), "missing source erased target");
  settings->SetAlias((source + L"\\file.txt").c_str());
  Check(!sync.StartAction(nullptr), "sync accepted a source file");
  settings->SetAlias(source.c_str());
  target_folder->SetAlias((source + L"\\file.txt").c_str());
  Check(!sync.StartAction(nullptr), "sync accepted a target file");
  target_folder->SetAlias(target.c_str());
  settings->SetAlias(L"C:relative-source");
  Check(!sync.StartAction(nullptr), "drive-relative sync path accepted");
  settings->SetAlias(source.c_str());

  const std::wstring external = base + L"\\external";
  Check(CEFile::CreateFolder(external.c_str()), "sync external fixture");
  WriteFixture(external + L"\\keep.txt", "external unchanged");
  CreateJunction(source + L"\\link", external);
  Check(!sync.StartAction(nullptr) && ReadFixture(external + L"\\keep.txt") == "external unchanged", "sync followed source junction");
  settings->GetFilters()->GetFlags()->SetFlag(enFILTERS_FOLDERS, TRUE);
  settings->GetFilters()->GetFlags()->SetFlag(enFILTERS_SYMLINK, TRUE);
  Check(sync.StartAction(nullptr), "excluded source junction failed sync");
  Check(RemoveDirectory((source + L"\\link").c_str()), "remove source junction fixture");
  settings->GetFilters()->GetFlags()->SetFlags(0);
  CreateJunction(target + L"\\link", external);
  Check(!sync.StartAction(nullptr) && ReadFixture(external + L"\\keep.txt") == "external unchanged", "sync followed target junction");
  Check(RemoveDirectory((target + L"\\link").c_str()), "remove target junction fixture");
  Check(CEFile::CreateFolder((target + L"\\file.txt-conflict").c_str()), "sync type conflict fixture");
  WriteFixture(source + L"\\file.txt-conflict", "file instead of folder");
  Check(!sync.StartAction(nullptr), "file/directory conflict silently accepted");
  Check(DeleteFile((source + L"\\file.txt-conflict").c_str()), "sync conflict cleanup");

  ContextSchedule schedule;
  auto* event_sync = new ActionSync;
  event_sync->GetSourceFolders()->AddEntry(DeviceFolder(source.substr(3).c_str()));
  event_sync->GetDestinationFolders()->AddEntry(DeviceFolder((base + L"\\job-target").substr(3).c_str()));
  schedule.GetActions()->AddEntry(event_sync);
  EventResult context;
  context.type = TYPE_EVENT_DEVICE;
  context.event_data = source.substr(0, 3);
  schedule.SetContext(context);
  Job job;
  job.SetSchedule(&schedule);
  schedule.GetActions()->DeleteAll();
  auto* job_sync = dynamic_cast<ActionSync*>(const_cast<ActionsContainer*>(job.GetActions())->GetEntry(0));
  Check(job_sync && job_sync->StartAction(&job) && ReadFixture(base + L"\\job-target\\file.txt") == "changed source length",
        "sync job lost event paths or referenced deleted source action");

  SyncEditor editor;
  AddBackupFolder(editor.GetSourceFolders(), source);
  AddBackupFolder(editor.GetDestinationFolders(), target);
  Check(!editor.Edit() && editor.GetDeleteExtra() && CString(editor.GetSourceFolders()->GetEntry(0)->GetAlias()) == source.c_str(),
        "sync cancel retained draft");
  editor.result_ = IDOK;
  Check(editor.Edit() && !editor.GetDeleteExtra() && CString(editor.GetAlias()) == L"edited sync",
        "sync editor did not publish accepted draft");
  CWnd host;
  Check(host.CreateEx(0, AfxRegisterWndClass(0), L"hidden sync host", WS_OVERLAPPED, CRect(0, 0, 500, 400), nullptr, 0),
        "sync hidden host");
  HiddenSyncDialog dialog(&sync);
  auto resource = HiddenDialogTemplate(ActionSyncDialog::IDD);
  Check(dialog.CreateIndirect(reinterpret_cast<LPCDLGTEMPLATE>(resource.data()), &host) && !dialog.IsWindowVisible(), "sync hidden editor");
  dialog.SetDlgItemText(IDC_EDIT_ALIAS, L"accepted sync");
  dialog.CheckDlgButton(IDC_40_DELETE_EXTRA, BST_UNCHECKED);
  dialog.Apply();
  Check(!sync.GetDeleteExtra() && CString(sync.GetAlias()) == L"accepted sync", "sync editor did not save options");
  if (::IsWindow(dialog.GetSafeHwnd())) {
    dialog.DestroyWindow();
  }
  host.DestroyWindow();
  const std::wstring empty_source = base + L"\\empty-source";
  const std::wstring empty_target = base + L"\\empty-target";
  Check(CEFile::CreateFolder(empty_source.c_str()) && CEFile::CreateFolder(empty_target.c_str()), "empty mirror fixtures");
  WriteFixture(empty_target + L"\\old.txt", "remove when source empty");
  ActionSync empty;
  AddBackupFolder(empty.GetSourceFolders(), empty_source);
  AddBackupFolder(empty.GetDestinationFolders(), empty_target);
  Check(empty.StartAction(nullptr) && !CEFile::IsExist((empty_target + L"\\old.txt").c_str()), "configured empty source did not mirror");
  Check(Core()->GetLanguage()->ActivateLanguage(L"Russian"), "sync Russian localization");
  ActionSync localized;
  Check(CString(localized.GetItemName()) == localized.GetAlias(), "sync localized action type name missing");
  std::unique_ptr<Entry> localized_copy(localized.GetNewCopy());
  Check(CString(localized_copy->GetItemName()) == localized.GetItemName(), "sync localized copy lost its action type name");
  Check(CString(localized.GetAlias()) ==
            L"\u0421\u0438\u043d\u0445\u0440\u043e\u043d\u0438\u0437\u0430\u0446\u0438\u044f \u0444\u0430\u0439\u043b\u043e\u0432",
        "sync Russian title missing");
  Check(Core()->GetLanguage()->ActivateLanguage(L"English"), "restore English after sync localization");
  std::cout << "one-way sync mirrors, scope/options, atomic hardlink safety, failures, JSON/jobs and hidden editor passed\n";
}

class HiddenCopyFidelityDialog : public ActionCopyDialog {
 public:

  explicit HiddenCopyFidelityDialog(ActionCopy* action) : ActionCopyDialog(action) {
  }

  void Apply() {
    OnOK();
  }
};

void MatchWriteTime(const std::wstring& source, const std::wstring& target) {
  BY_HANDLE_FILE_INFORMATION info = {};
  Check(file_ops::ReadIdentity(source, &info), "verification source time");
  const HANDLE file = CreateFile(target.c_str(), FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
  const BOOL set = file != INVALID_HANDLE_VALUE && SetFileTime(file, nullptr, nullptr, &info.ftLastWriteTime);
  if (file != INVALID_HANDLE_VALUE)
    CloseHandle(file);
  Check(set, "verification same-time fixture");
}

void TestFileFidelityOptions() {
  ActionCopy defaults;
  Check(!defaults.GetVerifyContents() && !defaults.GetAllowDecryptedDestination(), "new copy encryption defaults");
  picojson::object saved;
  Check(defaults.Save(saved), "fidelity defaults save");
  saved.erase("copy_verify_contents");
  saved.erase("copy_allow_decrypted_destination");
  ActionCopy legacy;
  Check(legacy.Load(saved) && !legacy.GetVerifyContents() && legacy.GetAllowDecryptedDestination(), "legacy copy behavior changed");
  saved["copy_verify_contents"] = picojson::value("yes");
  Check(!legacy.Load(saved), "invalid verification setting accepted");

  const std::wstring base =
      FixtureDirectory((L"fidelity-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  const std::wstring source = base + L"\\source", target = base + L"\\target";
  Check(CEFile::CreateFolder(source.c_str()), "fidelity source root");
  WriteFixture(source + L"\\data.bin", std::string(200000, 's'));
  ActionSync sync;
  AddBackupFolder(sync.GetSourceFolders(), source);
  AddBackupFolder(sync.GetDestinationFolders(), target);
  Check(sync.StartAction(nullptr), "fidelity initial copy");
  WriteFixture(target + L"\\data.bin", std::string(200000, 'x'));
  MatchWriteTime(source + L"\\data.bin", target + L"\\data.bin");
  Check(sync.StartAction(nullptr) && ReadFixture(target + L"\\data.bin") == std::string(200000, 'x'),
        "metadata-only incremental behavior changed");
  sync.SetVerifyContents(TRUE);
  Check(sync.StartAction(nullptr) && ReadFixture(target + L"\\data.bin") == std::string(200000, 's'),
        "content verification missed same-size/time target changes");
  int staged = 0;
  ObservedSync unchanged;
  unchanged.ActionSync::operator=(sync);
  unchanged.observe_ = [&](file_ops::Checkpoint point, const std::wstring&) {
    if (point == file_ops::Checkpoint::temporary_name)
      ++staged;
  };
  Check(unchanged.StartAction(nullptr) && staged == 0, "equal verified file was unnecessarily recopied");
  WriteFixture(source + L"\\data.bin:metadata", "source stream");
  WriteFixture(target + L"\\data.bin:metadata", "tampered stream");
  WriteFixture(target + L"\\data.bin:extra", "target only stream");
  MatchWriteTime(source + L"\\data.bin", target + L"\\data.bin");
  Check(sync.StartAction(nullptr) && ReadFixture(target + L"\\data.bin:metadata") == "source stream",
        "verified copy ignored named stream changes");
  const HANDLE extra =
      CreateFile((target + L"\\data.bin:extra").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
  const DWORD extra_error = GetLastError();
  if (extra != INVALID_HANDLE_VALUE)
    CloseHandle(extra);
  Check(extra == INVALID_HANDLE_VALUE && extra_error == ERROR_FILE_NOT_FOUND, "verified copy retained a target-only stream");
  sync.SetAllowDecryptedDestination(TRUE);
  Check(sync.Save(saved), "fidelity options save");
  ActionSync restored;
  Check(restored.Load(saved) && restored.GetVerifyContents() && restored.GetAllowDecryptedDestination(), "fidelity option round trip");
  std::unique_ptr<Entry> cloned(sync.GetNewCopy());
  auto* copied = dynamic_cast<ActionSync*>(cloned.get());
  Check(copied && copied->GetVerifyContents() && copied->GetAllowDecryptedDestination(), "job/editor copy lost fidelity options");

  // A changed source after enumeration cannot silently replace an old backup.
  FilesFolder source_folder(source.c_str()), target_folder(target.c_str());
  ItemRoot enumerated, destination;
  Check(enumerated.SetUp(&source_folder, TRUE) && destination.SetUp(&target_folder, FALSE) && destination.CreateLocaly(nullptr),
        "fidelity source snapshot");
  WriteFixture(source + L"\\data.bin", "changed after enumeration");
  ActionCopy copy;
  Check(!enumerated.ActionCopy(&destination, &copy) && ReadFixture(target + L"\\data.bin") == std::string(200000, 's'),
        "copy ignored captured source snapshot");

  CWnd host;
  Check(host.CreateEx(0, AfxRegisterWndClass(0), L"hidden fidelity host", WS_OVERLAPPED, CRect(0, 0, 600, 600), nullptr, 0),
        "fidelity host");
  const auto old_window = Core()->GetWindowsSet()->action_copy_editor_;
  Core()->GetWindowsSet()->action_copy_editor_.valid = 1;
  Core()->GetWindowsSet()->action_copy_editor_.width = 1;
  Core()->GetWindowsSet()->action_copy_editor_.height = 1;
  HiddenCopyFidelityDialog dialog(&copy);
  auto resource = HiddenDialogTemplate(ActionCopyDialog::IDD);
  Check(dialog.CreateIndirect(reinterpret_cast<LPCDLGTEMPLATE>(resource.data()), &host), "copy fidelity editor");
  CRect verify_rect, interval_rect, client_rect;
  dialog.GetDlgItem(IDC_COPY_VERIFY)->GetWindowRect(&verify_rect);
  dialog.GetDlgItem(IDC_10_COMBO_FULL_TYPE)->GetWindowRect(&interval_rect);
  dialog.ScreenToClient(&verify_rect);
  dialog.ScreenToClient(&interval_rect);
  dialog.GetClientRect(&client_rect);
  Check(verify_rect.top >= interval_rect.bottom && verify_rect.bottom <= client_rect.bottom,
        "restoring an old editor size overlapped or clipped fidelity controls");
  dialog.SetDlgItemText(IDC_EDIT_ALIAS, L"fidelity copy");
  dialog.CheckDlgButton(IDC_COPY_VERIFY, BST_CHECKED);
  dialog.CheckDlgButton(IDC_COPY_ALLOW_DECRYPTED, BST_CHECKED);
  dialog.Apply();
  Check(copy.GetVerifyContents() && copy.GetAllowDecryptedDestination(), "copy editor lost fidelity options");
  if (::IsWindow(dialog.GetSafeHwnd()))
    dialog.DestroyWindow();
  Core()->GetWindowsSet()->action_copy_editor_ = old_window;
  HiddenSyncDialog sync_dialog(&sync);
  auto sync_resource = HiddenDialogTemplate(ActionSyncDialog::IDD);
  Check(sync_dialog.CreateIndirect(reinterpret_cast<LPCDLGTEMPLATE>(sync_resource.data()), &host), "sync fidelity editor");
  Check(sync_dialog.IsDlgButtonChecked(IDC_COPY_VERIFY) == BST_CHECKED &&
            sync_dialog.IsDlgButtonChecked(IDC_COPY_ALLOW_DECRYPTED) == BST_CHECKED,
        "sync editor did not load fidelity options");
  sync_dialog.CheckDlgButton(IDC_COPY_VERIFY, BST_UNCHECKED);
  sync_dialog.CheckDlgButton(IDC_COPY_ALLOW_DECRYPTED, BST_UNCHECKED);
  sync_dialog.Apply();
  Check(!sync.GetVerifyContents() && !sync.GetAllowDecryptedDestination(), "sync editor lost fidelity options");
  if (::IsWindow(sync_dialog.GetSafeHwnd()))
    sync_dialog.DestroyWindow();
  host.DestroyWindow();
  std::cout << "content verification, named streams, encryption policy persistence, source snapshots and editors passed\n";
}

void TestUpdaterAndHttp() {
  CEHTTPReader reader;
  const std::string text = "multiple network chunks";
  reader.AllocateBuffer(static_cast<DWORD>(text.size()));
  size_t offset = 0;
  int calls = 0;
  const auto chunks = [&](LPBYTE buffer, DWORD capacity, LPDWORD read) -> BOOL {
    ++calls;
    *read = static_cast<DWORD>(std::min<size_t>(3, std::min<size_t>(capacity, text.size() - offset)));
    memcpy(buffer, text.data() + offset, *read);
    offset += *read;
    return TRUE;
  };
  Check(reader.ReadResponse(chunks) == text.size() && reader.LastReadSucceeded() && calls > 2 &&
            std::string(reinterpret_cast<LPCSTR>(reader.GetBuffer())) == text && reader.GetBuffer()[text.size()] == 0,
        "HTTP response truncated or unterminated");
  reader.AllocateBuffer(4);
  offset = 0;
  Check(reader.ReadResponse(chunks) == 0 && !reader.LastReadSucceeded() && reader.GetBuffer()[0] == 0,
        "oversized HTTP response accepted partial content");
  Check(reader.ReadResponse([](LPBYTE, DWORD, LPDWORD read) {
    *read = 0;
    return TRUE;
  }) == 0 && reader.LastReadSucceeded(),
        "empty HTTP EOF failed");
  calls = 0;
  Check(reader.ReadResponse([&](LPBYTE buffer, DWORD, LPDWORD read) -> BOOL {
    if (calls++ == 0) {
      *buffer = 'x';
      *read = 1;
      return TRUE;
    }
    SetLastError(ERROR_CONNECTION_ABORTED);
    return FALSE;
  }) == 0 && !reader.LastReadSucceeded() &&
            reader.GetBuffer()[0] == 0,
        "interrupted HTTP response retained partial data");
  Check(reader.ReadResponse([](LPBYTE, DWORD capacity, LPDWORD read) {
    *read = capacity + 1;
    return TRUE;
  }) == 0 && !reader.LastReadSucceeded(),
        "invalid HTTP read length accepted");
  calls = 0;
  reader.SetCancellation([&]() {
    return calls > 0;
  });
  Check(reader.ReadResponse([&](LPBYTE buffer, DWORD, LPDWORD read) {
    ++calls;
    *buffer = 'x';
    *read = 1;
    return TRUE;
  }) == 0 && !reader.LastReadSucceeded() &&
            calls == 1 && reader.GetBuffer()[0] == 0,
        "HTTP cancellation ignored");

  for (int i = 0; i < 5; ++i) {
    ControlledUpdater updater;
    Check(updater.Start() && !updater.Start(), "duplicate updater worker accepted");
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(3);
    while (!updater.entered_ && std::chrono::steady_clock::now() < deadline) {
      std::this_thread::yield();
    }
    Check(updater.entered_, "updater worker did not start");
    updater.Shutdown();
    Check(updater.finished_ && !updater.Start(), "updater shutdown did not join or prevented restart incorrectly");
    updater.Shutdown();
  }
  {
    ControlledUpdater updater;
    updater.fail_ = true;
    Check(updater.Start(), "failed updater start");
    updater.Shutdown();
  }
  {
    ControlledUpdater updater;
    updater.complete_ = true;
    Check(updater.Start(), "completed updater start");
    updater.Shutdown();
    Check(updater.finished_, "completed updater join failed");
  }
  CEUpdaterService idle;
  idle.Shutdown();
  idle.Poll(nullptr);
  std::cout << "complete/empty/oversized/interrupted HTTP responses, cancellation and owned updater shutdown passed\n";
}

enum class ArchiveFault {
  none,
  short_write,
  compression,
  write_failure,
  zero_write,
  flush,
  close,
  missing_source,
  replaced_source,
  read_failure,
  callback_failure,
  side_volume,
  invalid_seek,
  exception,
  publication,
  foreign_temp,
  readonly_target,
  writable_hardlink,
  source_alias
};

class FixtureCompressor : public IOutArchive, public CMyUnknownImp {
 public:

  MY_UNKNOWN_IMP1(IOutArchive)

  explicit FixtureCompressor(ArchiveFault fault) : fault_(fault) {
  }

  STDMETHOD(GetFileTimeType)(UInt32* type) {
    *type = NFileTimeType::kWindows;
    return S_OK;
  }

  STDMETHOD(UpdateItems)(ISequentialOutStream* output, UInt32 count, IArchiveUpdateCallback* callback) {
    const char bytes[] = "fake archive fixture";
    UInt32 written = 0;
    output->Write(bytes, sizeof(bytes) - 1, &written);
    CMyComPtr<IOutStream> seekable;
    if (output->QueryInterface(IID_IOutStream, reinterpret_cast<void**>(&seekable)) != S_OK) {
      return E_FAIL;
    }
    seekable->Seek(0, FILE_BEGIN, nullptr);
    output->Write("FAKE", 4, &written);
    seekable->SetSize(sizeof(bytes) - 1);
    for (UInt32 i = 0; i < count; ++i) {
      CMyComPtr<ISequentialInStream> input;
      if (callback->GetStream(i, &input) == S_OK && input) {
        char buffer[64];
        UInt32 read = 0;
        input->Read(buffer, sizeof(buffer), &read);
      }
      callback->SetOperationResult(fault_ == ArchiveFault::callback_failure ? NArchive::NUpdate::NOperationResult::kError
                                                                            : NArchive::NUpdate::NOperationResult::kOK);
    }
    if (fault_ == ArchiveFault::invalid_seek) {
      seekable->Seek(-1, FILE_BEGIN, nullptr);
    }
    if (fault_ == ArchiveFault::side_volume) {
      CMyComPtr<IArchiveUpdateCallback2> volumes;
      if (callback->QueryInterface(IID_IArchiveUpdateCallback2, reinterpret_cast<void**>(&volumes)) != S_OK) {
        return E_FAIL;
      }
      CMyComPtr<ISequentialOutStream> volume;
      volumes->GetVolumeStream(0, &volume);
      if (volume) {
        return E_FAIL;
      }
    }
    // Intentionally ignore stream/callback errors: adapter checks must remain
    // sticky even when a compressor reports S_OK after encountering an error.
    return fault_ == ArchiveFault::compression ? E_FAIL : S_OK;
  }

 private:

  ArchiveFault fault_;
};

class FaultArchive : public CE7Zip {
 public:

  ArchiveFault fault_ = ArchiveFault::none;
  std::wstring source_, foreign_;
  int write_calls_ = 0;
  file_ops::Observer observe_;

 protected:

  HRESULT EncodeArchive(IOutStream* output, LPCWSTR) override {
    if (fault_ == ArchiveFault::exception) {
      UInt32 written = 0;
      output->Write("partial", 7, &written);
      throw std::runtime_error("injected adapter interruption");
    }
    if (fault_ == ArchiveFault::missing_source || fault_ == ArchiveFault::replaced_source) {
      Check(DeleteFile(source_.c_str()), "archive missing/replaced source fixture");
      if (fault_ == ArchiveFault::replaced_source) {
        WriteFixture(source_, "replacement source must survive");
      }
    }
    CMyComPtr<IOutArchive> compressor(new FixtureCompressor(fault_));
    return EncodeWithCompressor(output, compressor);
  }

  BOOL ReadInput(HANDLE file, void* data, DWORD size, DWORD* read) override {
    if (fault_ == ArchiveFault::read_failure) {
      *read = 0;
      SetLastError(ERROR_READ_FAULT);
      return FALSE;
    }
    return CE7Zip::ReadInput(file, data, size, read);
  }

  BOOL WriteOutput(HANDLE file, const void* data, DWORD size, DWORD* written) override {
    ++write_calls_;
    if (fault_ == ArchiveFault::zero_write) {
      *written = 0;
      return TRUE;
    }
    if (fault_ == ArchiveFault::write_failure && write_calls_ > 1) {
      *written = 0;
      SetLastError(ERROR_DISK_FULL);
      return FALSE;
    }
    return CE7Zip::WriteOutput(
        file,
        data,
        fault_ == ArchiveFault::short_write || fault_ == ArchiveFault::write_failure ? std::min<DWORD>(3, size) : size,
        written);
  }

  BOOL FlushOutput(HANDLE file) override {
    if (fault_ == ArchiveFault::flush) {
      SetLastError(ERROR_WRITE_FAULT);
      return FALSE;
    }
    return CE7Zip::FlushOutput(file);
  }

  BOOL CloseOutput(HANDLE file) override {
    const BOOL closed = CE7Zip::CloseOutput(file);
    return fault_ == ArchiveFault::close ? FALSE : closed;
  }

  void OnFileCheckpoint(file_ops::Checkpoint point, const std::wstring& path) override {
    if (fault_ == ArchiveFault::foreign_temp && point == file_ops::Checkpoint::temporary_name) {
      WriteFixture(path, "foreign temporary must survive");
      foreign_ = path;
    }
    if (observe_)
      observe_(point, path);
  }
};

void TestAtomicArchivePublication() {
  const std::wstring base =
      FixtureDirectory((L"atomic-archive-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  const ArchiveFault faults[] = {ArchiveFault::none,
                                 ArchiveFault::short_write,
                                 ArchiveFault::compression,
                                 ArchiveFault::write_failure,
                                 ArchiveFault::zero_write,
                                 ArchiveFault::flush,
                                 ArchiveFault::close,
                                 ArchiveFault::missing_source,
                                 ArchiveFault::replaced_source,
                                 ArchiveFault::read_failure,
                                 ArchiveFault::callback_failure,
                                 ArchiveFault::side_volume,
                                 ArchiveFault::invalid_seek,
                                 ArchiveFault::exception,
                                 ArchiveFault::publication,
                                 ArchiveFault::foreign_temp,
                                 ArchiveFault::readonly_target,
                                 ArchiveFault::writable_hardlink,
                                 ArchiveFault::source_alias};
  for (int i = 0; i < static_cast<int>(_countof(faults)); ++i) {
    const std::wstring root = base + L"\\" + std::to_wstring(i);
    const std::wstring source = root + L"\\source\\input.txt";
    const std::wstring output = faults[i] == ArchiveFault::source_alias ? source : root + L"\\output.7z";
    Check(CEFile::CreateFolder((root + L"\\source").c_str()), "atomic archive root");
    WriteFixture(source, "original input");
    if (faults[i] != ArchiveFault::source_alias) {
      WriteFixture(output, "last good archive");
    }
    const std::wstring original = root + L"\\outside-peer.txt";
    if (faults[i] == ArchiveFault::writable_hardlink) {
      Check(DeleteFile(output.c_str()), "archive hardlink output removal");
      WriteFixture(original, "last good archive");
      Check(CreateHardLink(output.c_str(), original.c_str(), nullptr), "archive hardlink fixture");
    }
    if (faults[i] == ArchiveFault::readonly_target) {
      Check(SetFileAttributes(output.c_str(), FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN), "archive readonly target");
    }
    FaultArchive archive;
    archive.fault_ = faults[i];
    archive.source_ = source;
    Check(archive.AddFileToArchive(L"input.txt", source.c_str()), "archive source snapshot");
    FilesFolder folder(root.c_str());
    ItemRoot guards;
    Check(guards.SetUp(&folder, FALSE) && guards.CreateLocaly(nullptr), "archive caller destination guard");
    archive.SetDestinationGuard(&guards);
    const HANDLE locked = faults[i] == ArchiveFault::publication
                              ? CreateFile(output.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr)
                              : INVALID_HANDLE_VALUE;
    Check(faults[i] != ArchiveFault::publication || locked != INVALID_HANDLE_VALUE, "archive publication lock");
    const BOOL published = archive.CloseArhive(output.c_str());
    if (locked != INVALID_HANDLE_VALUE) {
      CloseHandle(locked);
    }
    const bool success =
        faults[i] == ArchiveFault::none || faults[i] == ArchiveFault::short_write || faults[i] == ArchiveFault::writable_hardlink;
    Check((published != FALSE) == success, ("archive publication fault outcome: " + std::to_string(i)).c_str());
    Check(ReadFixture(output) == (success                                   ? "FAKE archive fixture"
                                  : faults[i] == ArchiveFault::source_alias ? "original input"
                                                                            : "last good archive"),
          "archive failure destroyed previous output");
    if (faults[i] == ArchiveFault::writable_hardlink) {
      Check(ReadFixture(original) == "last good archive", "archive replacement overwrote another hardlink name");
    }
    if (faults[i] == ArchiveFault::readonly_target) {
      Check((GetFileAttributes(output.c_str()) & (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN)) ==
                (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN),
            "archive failure changed output attributes");
    }
    if (faults[i] != ArchiveFault::missing_source && faults[i] != ArchiveFault::replaced_source) {
      Check(ReadFixture(source) == "original input", "archive publication modified source");
    }
    if (faults[i] == ArchiveFault::replaced_source) {
      Check(ReadFixture(source) == "replacement source must survive", "archive modified a replaced source");
    }
    if (!archive.foreign_.empty()) {
      Check(ReadFixture(archive.foreign_) == "foreign temporary must survive", "archive cleaned an unowned temporary");
    } else {
      WIN32_FIND_DATA found = {};
      const HANDLE find = FindFirstFile((root + L"\\bts*.tmp").c_str(), &found);
      if (find != INVALID_HANDLE_VALUE) {
        FindClose(find);
      }
      Check(find == INVALID_HANDLE_VALUE, "archive left an owned temporary");
    }
  }
  std::wstring parent;
  Check(file_ops::Parent(L"C:\\output.7z", &parent) && parent == L"C:\\", "archive drive-root parent became drive-relative");
  std::cout << "atomic archive publication, sticky compression/read/write errors, flush/close, source identity and cleanup passed\n";
}

void CheckNoOwnedTemporaries(const std::wstring& directory) {
  WIN32_FIND_DATA found = {};
  const HANDLE find = FindFirstFile((directory + L"\\bts*.tmp").c_str(), &found);
  if (find != INVALID_HANDLE_VALUE)
    FindClose(find);
  Check(find == INVALID_HANDLE_VALUE, "publication left an owned temporary name");
}

// Model only CopyFileEx's documented destination-link resolution. A foreign
// regular file stands in for the link object so this runs without link privilege;
// real native copying, callbacks and the production flag selection still run.
class CopyLinkCollision {
 public:

  explicit CopyLinkCollision(const std::wstring& referent) : referent_(referent) {
    Check(active == nullptr, "nested copy API collision fixture");
    active = this;
  }

  ~CopyLinkCollision() {
    active = nullptr;
  }

  static BOOL WINAPI Copy(LPCWSTR source, LPCWSTR destination, LPPROGRESS_ROUTINE progress, LPVOID context, LPBOOL cancel, DWORD flags) {
    active->called_ = true;
    active->flags_ = flags;
    return CopyFileExW(source, flags & COPY_FILE_COPY_SYMLINK ? destination : active->referent_.c_str(), progress, context, cancel, flags);
  }

  std::wstring referent_;
  DWORD flags_ = 0;
  bool called_ = false;

 private:

  static CopyLinkCollision* active;
};

CopyLinkCollision* CopyLinkCollision::active = nullptr;

void TestExclusiveNativeCopy() {
  const std::wstring base =
      FixtureDirectory((L"exclusive-copy-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  const std::wstring source_root = base + L"\\source", target_root = base + L"\\target";
  Check(CEFile::CreateFolder(source_root.c_str()) && CEFile::CreateFolder(target_root.c_str()), "exclusive copy folders");
  const std::wstring source = source_root + L"\\payload.txt";
  WriteFixture(source, "authoritative payload");
  for (int scenario = 0; scenario < 4; ++scenario) {
    const bool existed = scenario >= 2, allow_decrypted = scenario % 2 != 0;
    // Redirecting a dangling temporary into the source tree must not create it.
    const std::wstring referent = source_root + L"\\unrequested-" + std::to_wstring(scenario);
    const std::wstring target = target_root + L"\\output-" + std::to_wstring(scenario);
    WriteFixture(target, "last backup");
    if (existed)
      WriteFixture(referent, "outside target must survive");
    std::wstring foreign;
    {
      file_ops::Operation operation(nullptr);
      Check(static_cast<bool>(operation), "exclusive copy operation");
      ItemRoot guards;
      Check(guards.LockDirectory(source_root.c_str()) && guards.LockDirectory(target_root.c_str()), "exclusive copy guards");
      const file_ops::Observer observe = [&](file_ops::Checkpoint point, const std::wstring& path) {
        if (point == file_ops::Checkpoint::temporary_name) {
          foreign = path;
          WriteFixture(path, "foreign name must survive");
        }
      };
      CopyLinkCollision collision(referent);
      Check(!file_ops::CopyRegular(
                source, target, nullptr, FALSE, FALSE, &guards, observe, false, false, allow_decrypted, CopyLinkCollision::Copy),
            "foreign temporary collision unexpectedly succeeded");
      Check(collision.called_ && ((collision.flags_ & COPY_FILE_ALLOW_DECRYPTED_DESTINATION) != 0) == allow_decrypted &&
                !(collision.flags_ & COPY_FILE_OPEN_SOURCE_FOR_WRITE),
            "exclusive copy changed EFS policy or requested source writes");
      const auto failure = file_ops::GetFailureDiagnostic();
      Check(failure.stage && wcscmp(failure.stage, L"native_copy_or_flush") == 0 &&
                (failure.error == ERROR_FILE_EXISTS || failure.error == ERROR_ALREADY_EXISTS),
            "temporary collision lost the native error");
    }
    Check(!foreign.empty() && ReadFixture(foreign) == "foreign name must survive" && ReadFixture(target) == "last backup" &&
              ReadFixture(source) == "authoritative payload",
          "temporary collision changed source, previous backup or foreign name");
    if (existed)
      Check(ReadFixture(referent) == "outside target must survive", "copy changed a foreign referent");
    else
      Check(GetFileAttributes(referent.c_str()) == INVALID_FILE_ATTRIBUTES, "copy created a dangling temporary's source-side referent");
    Check(DeleteFile(foreign.c_str()), "foreign collision fixture cleanup");
  }

  {
    ItemRoot guards;
    Check(guards.LockDirectory(source_root.c_str()) && guards.LockDirectory(target_root.c_str()), "ordinary exclusive copy guards");
    const std::wstring target = target_root + L"\\ordinary.txt";
    Check(file_ops::CopyRegular(source, target, nullptr, FALSE, FALSE, &guards, file_ops::Observer(), false, false, false) &&
              ReadFixture(target) == "authoritative payload",
          "exclusive copy flags rejected an ordinary file");
    std::wstring foreign;
    const file_ops::Observer observe = [&](file_ops::Checkpoint point, const std::wstring& path) {
      if (point == file_ops::Checkpoint::temporary_name) {
        foreign = path;
        WriteFixture(path, "ordinary collision must survive");
      }
    };
    Check(!file_ops::CopyRegular(source, target, nullptr, FALSE, FALSE, &guards, observe) &&
              ReadFixture(foreign) == "ordinary collision must survive" && ReadFixture(target) == "authoritative payload",
          "native ordinary collision damaged an existing name");
    Check(DeleteFile(foreign.c_str()), "ordinary collision cleanup");
  }

  const std::wstring sync_source = base + L"\\sync-source", sync_target = base + L"\\sync-target";
  Check(CEFile::CreateFolder(sync_source.c_str()) && CEFile::CreateFolder(sync_target.c_str()), "collision sync folders");
  WriteFixture(sync_source + L"\\a.txt", "new first input");
  WriteFixture(sync_source + L"\\z.txt", "new later input");
  WriteFixture(sync_target + L"\\a.txt", "old first backup");
  WriteFixture(sync_target + L"\\z.txt", "old later backup");
  WriteFixture(sync_target + L"\\extra.txt", "do not prune");
  ObservedSync sync;
  AddBackupFolder(sync.GetSourceFolders(), sync_source);
  AddBackupFolder(sync.GetDestinationFolders(), sync_target);
  int attempts = 0;
  std::wstring collision_name;
  sync.observe_ = [&](file_ops::Checkpoint point, const std::wstring& path) {
    if (point == file_ops::Checkpoint::temporary_name) {
      ++attempts;
      if (collision_name.empty()) {
        collision_name = path;
        WriteFixture(path, "foreign sync name");
      }
    }
  };
  Check(!sync.StartAction(nullptr) && attempts == 1 && ReadFixture(sync_target + L"\\a.txt") == "old first backup" &&
            ReadFixture(sync_target + L"\\z.txt") == "old later backup" && ReadFixture(sync_target + L"\\extra.txt") == "do not prune" &&
            ReadFixture(sync_source + L"\\a.txt") == "new first input" && ReadFixture(sync_source + L"\\z.txt") == "new later input" &&
            ReadFixture(collision_name) == "foreign sync name",
        "sync continued copying/pruning after a temporary collision");
  Check(DeleteFile(collision_name.c_str()), "sync collision cleanup");
  CheckNoOwnedTemporaries(sync_target);

  const std::wstring probe = base + L"\\privilege-probe";
  if (CreateSymbolicLink(probe.c_str(), source.c_str(), 0)) {
    Check(DeleteFile(probe.c_str()), "symbolic-link privilege probe cleanup");
    for (int existed = 0; existed < 2; ++existed) {
      const std::wstring referent = source_root + L"\\native-referent-" + std::to_wstring(existed);
      const std::wstring target = target_root + L"\\native-output-" + std::to_wstring(existed);
      if (existed)
        WriteFixture(referent, "native referent must survive");
      WriteFixture(target, "last native backup");
      std::wstring link;
      {
        ItemRoot guards;
        Check(guards.LockDirectory(source_root.c_str()) && guards.LockDirectory(target_root.c_str()), "native collision guards");
        const file_ops::Observer observe = [&](file_ops::Checkpoint point, const std::wstring& path) {
          if (point == file_ops::Checkpoint::temporary_name) {
            Check(CreateSymbolicLink(path.c_str(), referent.c_str(), 0) != FALSE, "native temporary link creation");
            link = path;
          }
        };
        Check(!file_ops::CopyRegular(source, target, nullptr, FALSE, FALSE, &guards, observe), "native temporary link collision succeeded");
      }
      BY_HANDLE_FILE_INFORMATION info = {};
      Check(!link.empty() && file_ops::ReadIdentity(link, &info, true) && (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT),
            "native collision removed or replaced the foreign link");
      Check(ReadFixture(target) == "last native backup" && ReadFixture(source) == "authoritative payload", "native collision changed data");
      if (existed)
        Check(ReadFixture(referent) == "native referent must survive", "native collision changed its referent");
      else
        Check(GetFileAttributes(referent.c_str()) == INVALID_FILE_ATTRIBUTES, "native collision created its missing referent");
      Check(DeleteFile(link.c_str()), "native collision link cleanup");
    }
    std::cout << "native existing and dangling temporary symbolic-link collisions passed\n";
  } else {
    const DWORD error = GetLastError();
    Check(error == ERROR_PRIVILEGE_NOT_HELD, "unexpected symbolic-link fixture error");
    std::cout << "native temporary symbolic-link cases skipped: privilege unavailable (win32 " << error << ")\n";
  }
  CheckNoOwnedTemporaries(target_root);
  std::cout << "exclusive native copy, ordinary collisions and documented link-resolution/EFS policy cases passed\n";
}

DWORD rename_api_error = ERROR_SUCCESS, legacy_rename_error = ERROR_SUCCESS;
int rename_api_calls = 0;
Job* cancel_rename_job = nullptr;

BOOL WINAPI FixtureRename(HANDLE, FILE_INFO_BY_HANDLE_CLASS kind, LPVOID data, DWORD size) {
  auto* rename = static_cast<FILE_RENAME_INFO*>(data);
  Check(size >= sizeof(FILE_RENAME_INFO) && rename->RootDirectory == nullptr, "rename API buffer contract");
  ++rename_api_calls;
  if (kind == FileRenameInfoEx) {
    Check(rename_api_calls == 1 && rename->Flags == (FILE_RENAME_FLAG_REPLACE_IF_EXISTS | FILE_RENAME_FLAG_POSIX_SEMANTICS),
          "modern rename flags changed source/read-only policy");
    if (cancel_rename_job)
      cancel_rename_job->RequestCancel();
    SetLastError(rename_api_error);
    return rename_api_error == ERROR_SUCCESS;
  }
  Check(kind == FileRenameInfo && rename_api_calls == 2 && rename->Flags == 1, "legacy fallback buffer was not reset");
  SetLastError(legacy_rename_error);
  return legacy_rename_error == ERROR_SUCCESS;
}

void TestRenameApiContracts() {
  const DWORD errors[] = {ERROR_SUCCESS,
                          ERROR_INVALID_PARAMETER,
                          ERROR_NOT_SUPPORTED,
                          ERROR_INVALID_FUNCTION,
                          ERROR_CALL_NOT_IMPLEMENTED,
                          ERROR_ACCESS_DENIED,
                          ERROR_SHARING_VIOLATION,
                          ERROR_CANCELLED,
                          ERROR_DISK_FULL};
  for (DWORD error : errors) {
    FILE_RENAME_INFO rename = {};
    rename_api_error = error;
    legacy_rename_error = ERROR_SUCCESS;
    rename_api_calls = 0;
    const bool fallback = error == ERROR_INVALID_PARAMETER || error == ERROR_NOT_SUPPORTED || error == ERROR_INVALID_FUNCTION ||
                          error == ERROR_CALL_NOT_IMPLEMENTED;
    const bool result = file_ops::RenameOutput(INVALID_HANDLE_VALUE, &rename, sizeof(rename), FixtureRename);
    Check(result == (error == ERROR_SUCCESS || fallback) && rename_api_calls == (fallback ? 2 : 1), "rename retried a real failure");
    if (!result)
      Check(GetLastError() == error, "rename lost original native error");
    if (fallback) {
      rename_api_calls = 0;
      legacy_rename_error = ERROR_WRITE_FAULT;
      Check(!file_ops::RenameOutput(INVALID_HANDLE_VALUE, &rename, sizeof(rename), FixtureRename) && rename_api_calls == 2 &&
                GetLastError() == ERROR_WRITE_FAULT,
            "rename fallback hid a legacy failure");
    }
  }
  {
    Job job;
    file_ops::Operation operation(&job);
    Check(static_cast<bool>(operation), "rename cancellation lease");
    FILE_RENAME_INFO rename = {};
    rename_api_error = ERROR_NOT_SUPPORTED;
    rename_api_calls = 0;
    cancel_rename_job = &job;
    const bool result = file_ops::RenameOutput(INVALID_HANDLE_VALUE, &rename, sizeof(rename), FixtureRename);
    cancel_rename_job = nullptr;
    Check(!result && rename_api_calls == 1 && GetLastError() == ERROR_CANCELLED, "cancelled rename attempted legacy fallback");
  }
  std::cout << "modern rename flags, unsupported-only fallback, native errors and cancellation passed\n";
}

int disposition_calls = 0;
DWORD disposition_error = ERROR_SUCCESS, legacy_disposition_error = ERROR_SUCCESS;

BOOL WINAPI FixtureDisposition(HANDLE, FILE_INFO_BY_HANDLE_CLASS kind, LPVOID data, DWORD size) {
  ++disposition_calls;
  if (kind == FileDispositionInfoEx) {
    const auto* disposition = static_cast<FILE_DISPOSITION_INFO_EX*>(data);
    Check(disposition_calls == 1 && size == sizeof(*disposition) &&
              disposition->Flags == (FILE_DISPOSITION_FLAG_DELETE | FILE_DISPOSITION_FLAG_POSIX_SEMANTICS),
          "modern disposition bypassed read-only policy or changed flags");
    SetLastError(disposition_error);
    return disposition_error == ERROR_SUCCESS;
  }
  Check(kind == FileDispositionInfo && disposition_calls == 2 && size == sizeof(FILE_DISPOSITION_INFO) &&
            static_cast<FILE_DISPOSITION_INFO*>(data)->DeleteFile,
        "legacy disposition fallback contract");
  SetLastError(legacy_disposition_error);
  return legacy_disposition_error == ERROR_SUCCESS;
}

void TestDispositionApiContracts() {
  const DWORD errors[] = {ERROR_SUCCESS,
                          ERROR_INVALID_PARAMETER,
                          ERROR_NOT_SUPPORTED,
                          ERROR_INVALID_FUNCTION,
                          ERROR_CALL_NOT_IMPLEMENTED,
                          ERROR_ACCESS_DENIED,
                          ERROR_SHARING_VIOLATION,
                          ERROR_CANCELLED,
                          ERROR_DISK_FULL};
  for (DWORD error : errors) {
    disposition_error = error;
    legacy_disposition_error = ERROR_SUCCESS;
    disposition_calls = 0;
    const bool fallback = error == ERROR_INVALID_PARAMETER || error == ERROR_NOT_SUPPORTED || error == ERROR_INVALID_FUNCTION ||
                          error == ERROR_CALL_NOT_IMPLEMENTED;
    Check(file_ops::DeleteOpened(INVALID_HANDLE_VALUE, FixtureDisposition) == (error == ERROR_SUCCESS || fallback) &&
              disposition_calls == (fallback ? 2 : 1),
          "disposition retried an access/sharing failure");
    if (error != ERROR_SUCCESS && !fallback)
      Check(GetLastError() == error, "disposition lost native error");
    if (fallback) {
      disposition_calls = 0;
      legacy_disposition_error = ERROR_WRITE_FAULT;
      Check(!file_ops::DeleteOpened(INVALID_HANDLE_VALUE, FixtureDisposition) && disposition_calls == 2 &&
                GetLastError() == ERROR_WRITE_FAULT,
            "disposition fallback hid a native failure");
    }
  }
  Job job;
  file_ops::Operation operation(&job);
  Check(static_cast<bool>(operation), "cleanup cancellation lease");
  job.RequestCancel();
  disposition_error = ERROR_NOT_SUPPORTED;
  legacy_disposition_error = ERROR_SUCCESS;
  disposition_calls = 0;
  Check(file_ops::DeleteOpened(INVALID_HANDLE_VALUE, FixtureDisposition) && disposition_calls == 2,
        "job cancellation prevented owned temporary cleanup");
  std::cout << "POSIX disposition, unsupported-only fallback, preserved errors and cancellation cleanup passed\n";
}

class MappedReader {
 public:

  explicit MappedReader(const std::wstring& path)
      : file_(CreateFile(path.c_str(),
                         GENERIC_READ,
                         FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                         nullptr,
                         OPEN_EXISTING,
                         FILE_FLAG_OPEN_REPARSE_POINT,
                         nullptr)) {
    Check(file_.get() != INVALID_HANDLE_VALUE, "delete-shared reader open");
    mapping_ = CreateFileMapping(file_.get(), nullptr, PAGE_READONLY, 0, 0, nullptr);
    Check(mapping_ != nullptr, "delete-shared reader mapping");
    view_ = MapViewOfFile(mapping_, FILE_MAP_READ, 0, 0, 0);
    if (!view_)
      CloseHandle(mapping_);
    Check(view_ != nullptr, "delete-shared reader view");
  }

  ~MappedReader() {
    UnmapViewOfFile(view_);
    CloseHandle(mapping_);
  }

  void CheckBytes(const char* contents) const {
    Check(memcmp(view_, contents, strlen(contents)) == 0, "published replacement changed an existing reader's data");
  }

 private:

  file_ops::FileHandle file_;
  HANDLE mapping_ = nullptr;
  const void* view_ = nullptr;
};

void TestSharedReaderPublication() {
  const std::wstring base =
      FixtureDirectory((L"shared-reader-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  for (int kind = 0; kind < 4; ++kind) {
    const std::wstring root = base + L"\\" + std::to_wstring(kind), from = root + L"\\source", to = root + L"\\target";
    Check(CEFile::CreateFolder(from.c_str()) && CEFile::CreateFolder(to.c_str()), "shared-reader fixture folders");
    const std::wstring input = from + L"\\file.txt", target = to + (kind == 2 ? L"\\schedules.json" : L"\\file.txt");
    WriteFixture(input, "authoritative input");
    WriteFixture(target, "previous reader bytes");
    if (kind == 1)
      Check(SetFileAttributes(target.c_str(), FILE_ATTRIBUTE_READONLY), "shared-reader readonly target");
    MappedReader reader(target);
    if (kind < 2) {
      ActionCopy copy;
      ActionSync sync;
      sync.SetReplaceReadOnly(TRUE);
      ActionCopy* action = kind == 0 ? &copy : static_cast<ActionCopy*>(&sync);
      AddBackupFolder(action->GetSourceFolders(), from);
      AddBackupFolder(action->GetDestinationFolders(), to);
      Check(action->StartAction(nullptr) && ReadFixture(target) == "authoritative input", "shared reader blocked Copy/Sync publication");
    } else if (kind == 2) {
      FaultPersistence core;
      core.GetRunTimeSet()->user_data_folder_ = to.c_str();
      SchedulesContainer schedules;
      Schedule* schedule = new Schedule;
      schedule->SetAlias(L"reader-safe persistence");
      schedules.AddEntry(schedule);
      Check(core.SerializeContainer(L"schedules", &schedules, TRUE), "shared reader blocked persistence");
      SchedulesContainer loaded;
      Check(core.SerializeContainer(L"schedules", &loaded, FALSE) && loaded.GetEntriesCount() == 1, "shared-reader persistence reload");
    } else {
      FaultArchive archive;
      ItemRoot guards;
      Check(guards.LockDirectory(to.c_str()) && archive.AddFileToArchive(L"file.txt", input.c_str()), "shared-reader archive guard/source");
      archive.SetDestinationGuard(&guards);
      Check(archive.CloseArhive(target.c_str()) && ReadFixture(target) == "FAKE archive fixture",
            "shared reader blocked archive publication");
    }
    reader.CheckBytes("previous reader bytes");
    Check(ReadFixture(input) == "authoritative input", "shared-reader publication modified source");
    CheckNoOwnedTemporaries(to);
  }
  std::cout << "delete-shared mapped readers retain old bytes during Copy/readonly Sync/JSON/archive publication passed\n";
}

void TestInterruptedCopyCleanup() {
  const std::wstring base =
      FixtureDirectory((L"reader-cleanup-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  for (int fault = 0; fault < 3; ++fault) {
    const std::wstring root = base + L"\\" + std::to_wstring(fault), from = root + L"\\source", to = root + L"\\target";
    Check(CEFile::CreateFolder(from.c_str()) && CEFile::CreateFolder(to.c_str()), "interrupted reader fixture folders");
    WriteFixture(from + L"\\file.txt", "authoritative input");
    WriteFixture(to + L"\\file.txt", "old output");
    WriteFixture(to + L"\\extra.txt", "must survive failed run");
    if (fault == 0)
      Check(SetFileAttributes((to + L"\\file.txt").c_str(), FILE_ATTRIBUTE_READONLY), "interrupted readonly target");
    std::unique_ptr<MappedReader> reader;
    std::wstring temporary;
    ObservedSync sync;
    AddBackupFolder(sync.GetSourceFolders(), from);
    AddBackupFolder(sync.GetDestinationFolders(), to);
    {
      Job job;
      sync.observe_ = [&](file_ops::Checkpoint point, const std::wstring& path) {
        if (point == file_ops::Checkpoint::temporary_copied) {
          temporary = path;
          reader.reset(new MappedReader(path));
          if (fault == 1)
            job.RequestCancel();
          if (fault == 2)
            throw std::runtime_error("injected interruption with open temporary reader");
        }
      };
      bool completed = false, threw = false;
      try {
        completed = sync.StartAction(&job) != FALSE;
      } catch (const std::runtime_error&) {
        threw = true;
      }
      Check(!completed && threw == (fault == 2), "interrupted copy with reader did not fail safely");
    }
    Check(reader && !temporary.empty() && GetFileAttributes(temporary.c_str()) == INVALID_FILE_ATTRIBUTES,
          "failed copy left its temporary visible while a mapped reader was open");
    CheckNoOwnedTemporaries(to);
    reader->CheckBytes("authoritative input");
    Check(ReadFixture(to + L"\\file.txt") == "old output" && ReadFixture(to + L"\\extra.txt") == "must survive failed run",
          "interrupted copy changed old output or pruned extras");
    sync.observe_ = file_ops::Observer();
    sync.SetReplaceReadOnly(TRUE);
    Check(sync.StartAction(nullptr) && ReadFixture(to + L"\\file.txt") == "authoritative input" &&
              GetFileAttributes((to + L"\\extra.txt").c_str()) == INVALID_FILE_ATTRIBUTES,
          "immediate Sync retry failed while an unlinked temporary reader remained open");
    reader->CheckBytes("authoritative input");
    Check(ReadFixture(from + L"\\file.txt") == "authoritative input", "reader cleanup/retry modified source");
  }
  {
    const std::wstring target = base + L"\\staged.json";
    std::unique_ptr<MappedReader> reader;
    std::wstring temporary;
    {
      file_ops::StagedFile output;
      Check(output.Create(target), "staged reader cleanup creation");
      DWORD written = 0;
      Check(WriteFile(output.get(), "staged payload", 14, &written, nullptr) && written == 14 && output.Flush(),
            "staged reader cleanup data");
      temporary = output.path();
      reader.reset(new MappedReader(temporary));
    }
    Check(GetFileAttributes(temporary.c_str()) == INVALID_FILE_ATTRIBUTES && GetFileAttributes(target.c_str()) == INVALID_FILE_ATTRIBUTES,
          "generated output cleanup retained a mapped temporary name");
    reader->CheckBytes("staged payload");
  }
  std::cout << "readonly/cancelled/interrupted Sync retry and staged cleanup unlink temporaries while readers retain bytes passed\n";
}

void TestCommittedPublication() {
  const std::wstring base =
      FixtureDirectory((L"committed-output-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  const size_t initial_guards = file_ops::GetResourceUsage().directory_handles;
  // Successful publication, failed re-locking, cancellation/exception after
  // commit, and cancellation before commit, with and without an old target.
  for (int scenario = 0; scenario < 10; ++scenario) {
    const int fault = scenario % 5;
    const bool existed = scenario >= 5;
    const std::wstring directory = base + L"\\" + std::to_wstring(scenario);
    Check(CEFile::CreateFolder(directory.c_str()), "committed output directory");
    const std::wstring target = directory + L"\\output.json";
    if (existed) {
      WriteFixture(target, "old output");
      Check(SetFileAttributes(target.c_str(), FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN), "old output attributes");
    }
    bool success = false, threw = false;
    {
      Job job;
      file_ops::Operation operation(&job);
      Check(static_cast<bool>(operation), "committed output lease");
      ItemRoot guards;
      Check(guards.LockDirectory(directory.c_str()), "committed output guard");
      file_ops::StagedFile output;
      Check(output.Create(target), "committed output creation");
      const char contents[] = "new output";
      DWORD written = 0;
      Check(WriteFile(output.get(), contents, sizeof(contents) - 1, &written, nullptr) && written == sizeof(contents) - 1 && output.Flush(),
            "committed output write");
      std::unique_ptr<file_ops::DirectoryBudget> budget;
      const file_ops::Observer observe = [&](file_ops::Checkpoint point, const std::wstring&) {
        if (point != file_ops::Checkpoint::output_published)
          return;
        if (fault == 1)
          budget.reset(new file_ops::DirectoryBudget(0));
        if (fault == 2)
          job.RequestCancel();
        if (fault == 3)
          throw std::runtime_error("injected post-commit exception");
      };
      if (fault == 4)
        job.RequestCancel();
      try {
        success = output.Publish(target, &guards, TRUE, observe);
      } catch (const std::runtime_error&) {
        threw = true;
      }
      Check(success == (fault == 0) && threw == (fault == 3), "committed output failure classification");
      if (fault == 1 || fault == 2) {
        const auto failure = file_ops::GetFailureDiagnostic();
        Check(failure.stage && wcscmp(failure.stage, L"rename_parent_relock") == 0 &&
                  failure.error == static_cast<DWORD>(fault == 1 ? ERROR_NOT_ENOUGH_QUOTA : ERROR_CANCELLED),
              "committed output lost re-lock diagnostic");
      }
    }
    if (fault == 4 && !existed) {
      Check(GetFileAttributes(target.c_str()) == INVALID_FILE_ATTRIBUTES, "pre-commit cancellation created a target");
    } else {
      Check(ReadFixture(target) == (fault == 4 ? "old output" : "new output"), "cleanup deleted or changed committed output");
      if (fault == 4)
        Check((GetFileAttributes(target.c_str()) & (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN)) ==
                  (FILE_ATTRIBUTE_READONLY | FILE_ATTRIBUTE_HIDDEN),
              "pre-commit failure changed previous attributes");
    }
    CheckNoOwnedTemporaries(directory);
  }

  const std::wstring persistence = base + L"\\persistence";
  Check(CEFile::CreateFolder(persistence.c_str()), "post-commit persistence directory");
  WriteFixture(persistence + L"\\schedules.json", "old configuration");
  {
    FaultPersistence core;
    core.GetRunTimeSet()->user_data_folder_ = persistence.c_str();
    std::unique_ptr<file_ops::DirectoryBudget> budget;
    core.observe_ = [&](file_ops::Checkpoint point, const std::wstring&) {
      if (point == file_ops::Checkpoint::output_published)
        budget.reset(new file_ops::DirectoryBudget(0));
    };
    SchedulesContainer schedules;
    Schedule* schedule = new Schedule;
    schedule->SetAlias(L"committed configuration");
    schedules.AddEntry(schedule);
    Check(!core.SerializeContainer(L"schedules", &schedules, TRUE), "post-commit persistence failure reported success");
    budget.reset();
    SchedulesContainer loaded;
    Check(core.SerializeContainer(L"schedules", &loaded, FALSE) && loaded.GetEntriesCount() == 1 &&
              CString(loaded.GetEntry(0)->GetAlias()) == L"committed configuration",
          "post-commit persistence cleanup lost the configuration");
  }
  CheckNoOwnedTemporaries(persistence);

  const std::wstring archive_root = base + L"\\archive";
  Check(CEFile::CreateFolder(archive_root.c_str()), "post-commit archive directory");
  const std::wstring source = archive_root + L"\\source.txt", target = archive_root + L"\\output.7z";
  WriteFixture(source, "original input");
  WriteFixture(target, "old archive");
  {
    FaultArchive archive;
    Check(archive.AddFileToArchive(L"source.txt", source.c_str()), "post-commit archive source");
    ItemRoot guards;
    Check(guards.LockDirectory(archive_root.c_str()), "post-commit archive guard");
    archive.SetDestinationGuard(&guards);
    std::unique_ptr<file_ops::DirectoryBudget> budget;
    archive.observe_ = [&](file_ops::Checkpoint point, const std::wstring&) {
      if (point == file_ops::Checkpoint::output_published)
        budget.reset(new file_ops::DirectoryBudget(0));
    };
    Check(!archive.CloseArhive(target.c_str()), "post-commit archive failure reported success");
  }
  Check(ReadFixture(target) == "FAKE archive fixture" && ReadFixture(source) == "original input", "post-commit archive cleanup lost data");
  CheckNoOwnedTemporaries(archive_root);

  for (int sync = 0; sync < 2; ++sync) {
    const std::wstring root = base + (sync ? L"\\sync" : L"\\copy");
    const std::wstring from = root + L"\\source", to = root + L"\\target";
    Check(CEFile::CreateFolder(from.c_str()) && CEFile::CreateFolder(to.c_str()), "post-commit action folders");
    WriteFixture(from + L"\\file.txt", "authoritative input");
    WriteFixture(from + L"\\z.txt", "later authoritative input");
    WriteFixture(to + L"\\file.txt", "old backup");
    WriteFixture(to + L"\\z.txt", "later old backup");
    WriteFixture(to + L"\\extra.txt", "must not prune after failure");
    std::unique_ptr<file_ops::DirectoryBudget> budget;
    std::wstring committed;
    const file_ops::Observer observe = [&](file_ops::Checkpoint point, const std::wstring& path) {
      if (point == file_ops::Checkpoint::output_published && committed.empty()) {
        committed = path;
        budget.reset(new file_ops::DirectoryBudget(0));
      }
    };
    ObservedCopy copy;
    ObservedSync mirror;
    ActionCopy* action = sync ? static_cast<ActionCopy*>(&mirror) : &copy;
    copy.observe_ = observe;
    mirror.observe_ = observe;
    AddBackupFolder(action->GetSourceFolders(), from);
    AddBackupFolder(action->GetDestinationFolders(), to);
    Check(!action->StartAction(nullptr), "post-commit action failure reported success");
    budget.reset();
    Check(!committed.empty() &&
              ReadFixture(to + L"\\file.txt") == (committed == to + L"\\file.txt" ? "authoritative input" : "old backup") &&
              ReadFixture(from + L"\\file.txt") == "authoritative input" &&
              ReadFixture(to + L"\\z.txt") == (committed == to + L"\\z.txt" ? "later authoritative input" : "later old backup") &&
              ReadFixture(from + L"\\z.txt") == "later authoritative input" &&
              ReadFixture(to + L"\\extra.txt") == "must not prune after failure",
          "post-commit action changed source, lost output or continued copying/pruning");
    CheckNoOwnedTemporaries(to);
  }
  const auto usage = file_ops::GetResourceUsage();
  Check(usage.directory_handles == initial_guards && usage.copy_stream_handles == 0, "post-commit failure leaked guards or copy streams");
  std::cout << "committed output survives re-lock failure, cancellation and exceptions; persistence/archive/Copy/Sync fail safely passed\n";
}

void TestArchiveIsolation() {
  const std::wstring base = FixtureDirectory(L"archive-isolation");
  const std::wstring source = base + L"\\source";
  const std::wstring first = base + L"\\first";
  const std::wstring second = base + L"\\second";
  Check(CEFile::CreateFolder(source.c_str()), "archive isolation source");
  WriteFixture(source + L"\\one.txt", "first file");
  WriteFixture(source + L"\\two.txt", "second file");
  ControlledArchive action;
  action.SetInfo(L"isolated");
  AddBackupFolder(action.GetSourceFolders(), source);
  AddBackupFolder(action.GetDestinationFolders(), first);
  AddBackupFolder(action.GetDestinationFolders(), second);
  Check(action.StartAction(nullptr) && action.destination_counts_ == std::vector<int>({2, 2}), "archive source sets accumulated");
  Check(action.StartAction(nullptr) && action.destination_counts_ == std::vector<int>({2, 2, 2, 2}), "archive state persisted across runs");

  const std::wstring output = base + L"\\existing.7z";
  const std::string original = "preserve existing archive";
  WriteFixture(output, original);
  CE7Zip archive;
  Check(!archive.CloseArhive(output.c_str(), (base + L"\\absent.dll").c_str()), "missing archive library succeeded");
  Check(ReadFixture(output) == original, "missing DLL changed existing archive");
  wchar_t system_directory[MAX_PATH] = {};
  Check(GetSystemDirectory(system_directory, MAX_PATH) > 0, "system DLL path");
  const std::wstring without_export = std::wstring(system_directory) + L"\\kernel32.dll";
  Check(!archive.CloseArhive(output.c_str(), without_export.c_str()), "missing CreateObject succeeded");
  Check(ReadFixture(output) == original, "missing export changed existing archive");
  for (int scenario = 0; scenario < 4; ++scenario) {
    ControlledArchive unsafe;
    unsafe.SetInfo(L"unsafe");
    AddBackupFolder(unsafe.GetSourceFolders(), source);
    const std::wstring safe = base + L"\\preflight-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(scenario);
    AddBackupFolder(unsafe.GetDestinationFolders(), safe);
    std::wstring overlap = scenario == 0 ? source : scenario == 1 ? source + L"\\nested-output" : base;
    if (scenario == 3) {
      overlap = base + L"\\linked-output";
      CreateJunction(overlap, second);
    }
    AddBackupFolder(unsafe.GetDestinationFolders(), overlap);
    Check(!unsafe.StartAction(nullptr) && unsafe.destination_counts_.empty() && !CEFile::IsExist(safe.c_str()),
          "archive mutated a destination before rejecting overlap or junction");
    Check(ReadFixture(source + L"\\one.txt") == "first file" && ReadFixture(source + L"\\two.txt") == "second file",
          "archive destination preflight changed source bytes");
    if (scenario == 3) {
      Check(RemoveDirectory(overlap.c_str()), "archive junction fixture cleanup");
    }
  }
  std::cout << "isolated archive destinations/runs and missing DLL/export preservation passed\n";
}

void TestBackupResults() {
  const std::wstring base = test_support::UniqueDirectory(L"backup-results");
  const std::wstring source = base + L"\\source";
  const std::wstring destination = base + L"\\destination";
  Check(CEFile::CreateFolder(source.c_str()) && CEFile::CreateFolder(destination.c_str()), "backup fixture directories");
  WriteFixture(source + L"\\good.txt", "good backup data");
  WriteFixture(source + L"\\locked.txt", "locked backup data");
  DeleteFile((destination + L"\\good.txt").c_str());
  DeleteFile((destination + L"\\locked.txt").c_str());
  const SYSTEMTIME calendar = CalendarTime(2020, 1, 1, 0, 0).ToSystemTime();
  FILETIME baseline;
  Check(SystemTimeToFileTime(&calendar, &baseline), "backup baseline fixture");
  WIN32_FIND_DATA metadata = {};
  Check(CEFile::GetStatus(source.c_str(), &metadata) && (metadata.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY), "directory metadata");
  Check(!CEFile::GetStatus((source + L"\\missing.txt").c_str(), &metadata) && metadata.dwFileAttributes == 0,
        "failed metadata returned success/stale attributes");

  ActionCopy missing;
  AddBackupFolder(missing.GetSourceFolders(), source + L"\\missing-directory");
  AddBackupFolder(missing.GetDestinationFolders(), destination);
  SeedBackupProgress(&missing, baseline);
  Check(!missing.StartAction(nullptr), "missing source directory succeeded");
  CheckUnchangedProgress(&missing, baseline);
  ActionCopy missing_file;
  AddBackupFolder(missing_file.GetSourceFolders(), source + L"\\missing.txt");
  AddBackupFolder(missing_file.GetDestinationFolders(), destination);
  SeedBackupProgress(&missing_file, baseline);
  Check(!missing_file.StartAction(nullptr), "missing selected source file succeeded");
  CheckUnchangedProgress(&missing_file, baseline);

  // A file disappearing after enumeration must fail even when its old timestamp
  // would have made it eligible to skip in an incremental backup.
  ItemRoot source_root;
  source_root.SetName(source.c_str());
  ItemFile vanished(&source_root);
  vanished.SetName(L"missing.txt");
  vanished.SetLastWriteTime(BackupTime(10));
  FilesFolder target_folder(destination.c_str());
  ItemRoot target;
  Check(target.SetUp(&target_folder, FALSE), "direct copy destination fixture");
  missing_file.CalculateFullBackup(&baseline);
  Check(!vanished.ActionCopy(&target, &missing_file), "vanished incremental source silently skipped");
  ControlledArchive vanished_archive;
  SeedBackupProgress(&vanished_archive, baseline);
  vanished_archive.CalculateFullBackup(&baseline);
  CE7Zip entries;
  Check(!vanished.ActionZip(&entries, &vanished_archive) && entries.GetFileCount() == 0, "vanished archive source silently skipped");

  const std::wstring invalid_destination = base + L"\\destination-is-file";
  WriteFixture(invalid_destination, "retain destination fixture");
  Check(!CEFile::CreateFolder(invalid_destination.c_str()), "existing file accepted as directory");
  ActionCopy invalid;
  AddBackupFolder(invalid.GetSourceFolders(), source);
  AddBackupFolder(invalid.GetDestinationFolders(), invalid_destination);
  SeedBackupProgress(&invalid, baseline);
  Check(!invalid.StartAction(nullptr) && ReadFixture(invalid_destination) == "retain destination fixture", "invalid destination succeeded");
  CheckUnchangedProgress(&invalid, baseline);
  ControlledArchive invalid_archive;
  AddBackupFolder(invalid_archive.GetSourceFolders(), source);
  AddBackupFolder(invalid_archive.GetDestinationFolders(), invalid_destination);
  SeedBackupProgress(&invalid_archive, baseline);
  Check(!invalid_archive.StartAction(nullptr) && invalid_archive.writes_ == 0, "failed archive directory creation succeeded");
  CheckUnchangedProgress(&invalid_archive, baseline);

  const HANDLE blocked_directory = CreateFile(
      source.c_str(), GENERIC_WRITE, 0, nullptr, OPEN_EXISTING, FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
  if (blocked_directory == INVALID_HANDLE_VALUE)
    file_ops::Fail(L"fixture_block_enumeration", source, GetLastError());
  Check(blocked_directory != INVALID_HANDLE_VALUE, "blocked enumeration fixture");
  ActionCopy enumeration;
  AddBackupFolder(enumeration.GetSourceFolders(), source);
  AddBackupFolder(enumeration.GetDestinationFolders(), destination);
  SeedBackupProgress(&enumeration, baseline);
  const BOOL enumerated = enumeration.StartAction(nullptr);
  CloseHandle(blocked_directory);
  Check(!enumerated, "unreadable directory enumeration succeeded");
  CheckUnchangedProgress(&enumeration, baseline);

  ActionCopy partial;
  AddBackupFolder(partial.GetSourceFolders(), source);
  AddBackupFolder(partial.GetDestinationFolders(), destination);
  SeedBackupProgress(&partial, baseline);
  const HANDLE locked_file = CreateFile((source + L"\\locked.txt").c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr);
  Check(locked_file != INVALID_HANDLE_VALUE, "locked copy fixture");
  const BOOL copied_partial = partial.StartAction(nullptr);
  CloseHandle(locked_file);
  Check(!copied_partial && ReadFixture(destination + L"\\good.txt") == "good backup data", "partial backup lost failure/result");
  CheckUnchangedProgress(&partial, baseline);
  Check(partial.StartAction(nullptr) && ReadFixture(destination + L"\\locked.txt") == "locked backup data", "retry successful copy failed");
  Check(BackupTicks(partial.GetTimeOfLastBackup()) > BackupTicks(baseline) && partial.GetBackupsSinceFullSource() == 3,
        "successful copy did not advance progress");

  // An old source still needs copying into a new destination. Equal timestamps
  // also cannot hide a changed file length.
  const std::wstring old_source = base + L"\\old-source";
  Check(CEFile::CreateFolder(old_source.c_str()), "old source fixture");
  WriteFixture(old_source + L"\\old.txt", "new length backup data");
  const HANDLE old_file =
      CreateFile((old_source + L"\\old.txt").c_str(), FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
  Check(old_file != INVALID_HANDLE_VALUE && SetFileTime(old_file, nullptr, nullptr, &baseline), "old source timestamp fixture");
  CloseHandle(old_file);
  ActionCopy old;
  AddBackupFolder(old.GetSourceFolders(), old_source);
  AddBackupFolder(old.GetDestinationFolders(), base + L"\\new-target\\nested");
  const FILETIME recent = BackupTime(BackupTicks(baseline) + 600000000ULL);
  SeedBackupProgress(&old, recent);
  Check(old.StartAction(nullptr) && ReadFixture(base + L"\\new-target\\nested\\old.txt") == "new length backup data",
        "old source omitted from new destination");
  WriteFixture(base + L"\\new-target\\nested\\old.txt", "short");
  const HANDLE short_file = CreateFile(
      (base + L"\\new-target\\nested\\old.txt").c_str(), FILE_WRITE_ATTRIBUTES, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
  Check(short_file != INVALID_HANDLE_VALUE && SetFileTime(short_file, nullptr, nullptr, &baseline), "same-time target fixture");
  CloseHandle(short_file);
  Check(old.StartAction(nullptr) && ReadFixture(base + L"\\new-target\\nested\\old.txt") == "new length backup data",
        "equal timestamp hid different file length");

  ActionCopy multi;
  AddBackupFolder(multi.GetSourceFolders(), source);
  AddBackupFolder(multi.GetSourceFolders(), source + L"\\missing-source");
  AddBackupFolder(multi.GetDestinationFolders(), destination);
  SeedBackupProgress(&multi, baseline);
  Check(!multi.StartAction(nullptr), "multi-source failure was reset by success");
  CheckUnchangedProgress(&multi, baseline);
  ActionCopy multi_target;
  AddBackupFolder(multi_target.GetSourceFolders(), source);
  AddBackupFolder(multi_target.GetDestinationFolders(), invalid_destination);
  AddBackupFolder(multi_target.GetDestinationFolders(), base + L"\\partial-target");
  SeedBackupProgress(&multi_target, baseline);
  Check(!multi_target.StartAction(nullptr) && !CEFile::IsExist((base + L"\\partial-target").c_str()),
        "copy destination preflight mutated another target");
  CheckUnchangedProgress(&multi_target, baseline);
  Schedule failed_schedule;
  ActionCopy* failed_action = new ActionCopy;
  AddBackupFolder(failed_action->GetSourceFolders(), source);
  AddBackupFolder(failed_action->GetDestinationFolders(), invalid_destination);
  SeedBackupProgress(failed_action, baseline);
  failed_schedule.GetActions()->AddEntry(failed_action);
  JobsContainer failed_jobs;
  failed_jobs.StartNew(&failed_schedule);
  failed_jobs.WaitForAll();
  CheckUnchangedProgress(failed_action, baseline);

  const std::wstring nested_source = base + L"\\nested-source";
  Check(CEFile::CreateFolder((nested_source + L"\\empty-child").c_str()), "nested empty source fixture");
  Check(CEFile::CreateFolder((nested_source + L"\\child").c_str()), "nested source fixture");
  WriteFixture(nested_source + L"\\child\\file.txt", "nested backup data");
  ActionCopy tree;
  AddBackupFolder(tree.GetSourceFolders(), nested_source, FALSE);
  AddBackupFolder(tree.GetDestinationFolders(), base + L"\\tree-target");
  Check(tree.StartAction(nullptr) && ReadFixture(base + L"\\tree-target\\nested-source\\child\\file.txt") == "nested backup data" &&
            (GetFileAttributes((base + L"\\tree-target\\nested-source\\empty-child").c_str()) & FILE_ATTRIBUTE_DIRECTORY),
        "nested/empty source directories were not copied");
  ActionCopy unconfigured;
  SeedBackupProgress(&unconfigured, baseline);
  Check(!unconfigured.StartAction(nullptr), "unconfigured empty backup succeeded");
  CheckUnchangedProgress(&unconfigured, baseline);
  const std::wstring empty_source = base + L"\\empty-source";
  Check(CEFile::CreateFolder(empty_source.c_str()), "empty source fixture");
  ActionCopy empty;
  AddBackupFolder(empty.GetSourceFolders(), empty_source, FALSE);
  AddBackupFolder(empty.GetDestinationFolders(), base + L"\\empty-target");
  Check(empty.StartAction(nullptr), "configured existing empty source failed");
  const DWORD empty_attributes = GetFileAttributes((base + L"\\empty-target\\empty-source").c_str());
  Check(empty_attributes != INVALID_FILE_ATTRIBUTES && (empty_attributes & FILE_ATTRIBUTE_DIRECTORY),
        "empty source directory not preserved");
  ControlledArchive empty_archive;
  AddBackupFolder(empty_archive.GetSourceFolders(), empty_source);
  AddBackupFolder(empty_archive.GetDestinationFolders(), base + L"\\empty-archive-target");
  Check(empty_archive.StartAction(nullptr) && empty_archive.writes_ == 1 && empty_archive.queued_files_ == 0,
        "configured empty archive source failed");

  ControlledArchive failed_archive;
  AddBackupFolder(failed_archive.GetSourceFolders(), source);
  AddBackupFolder(failed_archive.GetDestinationFolders(), base + L"\\archive-target");
  SeedBackupProgress(&failed_archive, baseline);
  failed_archive.succeed_ = false;
  Check(!failed_archive.StartAction(nullptr) && failed_archive.writes_ == 1 && failed_archive.queued_files_ == 2,
        "archive writer failure ignored");
  CheckUnchangedProgress(&failed_archive, baseline);
  failed_archive.succeed_ = true;
  Check(failed_archive.StartAction(nullptr) && failed_archive.queued_files_ == 2, "controlled archive success failed");
  Check(BackupTicks(failed_archive.GetTimeOfLastBackup()) > BackupTicks(baseline), "successful archive did not advance progress");
  ControlledArchive multi_destination;
  AddBackupFolder(multi_destination.GetSourceFolders(), source);
  AddBackupFolder(multi_destination.GetDestinationFolders(), invalid_destination);
  AddBackupFolder(multi_destination.GetDestinationFolders(), base + L"\\archive-partial");
  SeedBackupProgress(&multi_destination, baseline);
  Check(!multi_destination.StartAction(nullptr) && multi_destination.writes_ == 0,
        "archive preflight mutated a destination after invalid input");
  CheckUnchangedProgress(&multi_destination, baseline);
  std::cout << "missing/locked sources, metadata/enumeration/destination failures, partial results and progress integrity passed\n";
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

class MemorySampler {
 public:

  MemorySampler() {
    library_ = LoadLibraryW(L"psapi.dll");
    query_ = library_ ? reinterpret_cast<Query>(GetProcAddress(library_, "GetProcessMemoryInfo")) : nullptr;
    if (!query_) {
      if (library_)
        FreeLibrary(library_);
      throw std::runtime_error("memory sampler unavailable");
    }
    Sample();
    try {
      worker_ = std::thread([this] {
        while (!done_) {
          Sample();
          Sleep(5);
        }
      });
    } catch (...) {
      FreeLibrary(library_);
      throw;
    }
  }

  ~MemorySampler() {
    Stop();
    FreeLibrary(library_);
  }

  void Stop() {
    done_ = true;
    if (worker_.joinable()) {
      worker_.join();
      Sample();
    }
  }

  size_t private_bytes_ = 0, working_set_ = 0;
  DWORD handles_ = 0;

 private:

  using Query = BOOL(WINAPI*)(HANDLE, PPROCESS_MEMORY_COUNTERS, DWORD);

  void Sample() {
    PROCESS_MEMORY_COUNTERS_EX info = {};
    info.cb = sizeof(info);
    if (query_(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&info), sizeof(info))) {
      private_bytes_ = std::max(private_bytes_, static_cast<size_t>(info.PrivateUsage));
      working_set_ = std::max(working_set_, static_cast<size_t>(info.WorkingSetSize));
    }
    DWORD current = 0;
    if (GetProcessHandleCount(GetCurrentProcess(), &current))
      handles_ = std::max(handles_, current);
  }

  HMODULE library_ = nullptr;
  Query query_ = nullptr;
  std::atomic<bool> done_{false};
  std::thread worker_;
};

void BenchmarkFileOperations() {
  const std::wstring base =
      FixtureDirectory((L"filebench-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  const char* layouts[] = {"flat", "deep", "wide", "large", "streams"};
  for (int layout = 0; layout < 5; ++layout) {
    const std::wstring root = base + L"\\" + std::to_wstring(layout), source = root + L"\\source", target = root + L"\\target";
    Check(CEFile::CreateFolder(source.c_str()), "benchmark root");
    if (layout == 0) {
      for (int i = 0; i < 128; ++i)
        WriteFixture(source + L"\\file-" + std::to_wstring(i), std::string(1024, 'f'));
    } else if (layout == 1) {
      std::wstring folder(source);
      for (int i = 0; i < 16; ++i) {
        folder += L"\\d";
        Check(CEFile::CreateFolder(folder.c_str()), "deep benchmark");
        WriteFixture(folder + L"\\file", std::string(1024, 'd'));
      }
    } else if (layout == 2) {
      for (int i = 0; i < 32; ++i) {
        const std::wstring folder = source + L"\\dir-" + std::to_wstring(i);
        Check(CEFile::CreateFolder(folder.c_str()), "wide benchmark");
        WriteFixture(folder + L"\\a", std::string(1024, 'w'));
        WriteFixture(folder + L"\\b", std::string(1024, 'w'));
      }
    } else if (layout == 3) {
      const std::string block(4 * 1024 * 1024, 'l');
      for (int i = 0; i < 4; ++i)
        WriteFixture(source + L"\\large-" + std::to_wstring(i), block);
    } else {
      WriteFixture(source + L"\\file", std::string(1024, 's'));
      for (int i = 0; i < 8; ++i)
        WriteFixture(source + L"\\file:stream-" + std::to_wstring(i), std::string(1024, 's'));
    }
    ActionSync sync;
    AddBackupFolder(sync.GetSourceFolders(), source);
    AddBackupFolder(sync.GetDestinationFolders(), target);
    const char* phases[] = {"initial", "unchanged", "prune"};
    for (int phase = 0; phase < 3; ++phase) {
      if (phase == 2) {
        for (int i = 0; i < 16; ++i)
          WriteFixture(target + L"\\extra-" + std::to_wstring(i), "delete fixture");
      }
      MemorySampler memory;
      const auto start = std::chrono::steady_clock::now();
      const BOOL succeeded = sync.StartAction(nullptr);
      const auto elapsed = std::chrono::steady_clock::now() - start;
      memory.Stop();
      Check(succeeded, "file operation benchmark failed");
      if (phase == 2)
        for (int i = 0; i < 16; ++i)
          Check(!CEFile::IsExist((target + L"\\extra-" + std::to_wstring(i)).c_str()), "benchmark did not perform pruning");
      const auto scans = sync.GetScanStatistics();
      const auto resources = file_ops::GetResourceUsage();
      std::cout << "filebench," << layouts[layout] << ',' << phases[phase] << ','
                << std::chrono::duration_cast<std::chrono::microseconds>(elapsed).count() << ',' << scans.retained_records << ','
                << scans.metadata_reads << ',' << scans.record_bytes << ',' << resources.peak_directory_handles << ','
                << resources.peak_copy_stream_handles << ',' << memory.handles_ << ',' << memory.private_bytes_ << ','
                << memory.working_set_ << '\n';
    }
  }
  const std::wstring cancel_target = base + L"\\cancelled";
  Check(CEFile::CreateFolder(cancel_target.c_str()), "cancellation benchmark target");
  WriteFixture(cancel_target + L"\\large-0", "old backup");
  WriteFixture(cancel_target + L"\\retain", "retain on cancellation");
  ObservedSync cancelled;
  AddBackupFolder(cancelled.GetSourceFolders(), base + L"\\3\\source");
  AddBackupFolder(cancelled.GetDestinationFolders(), cancel_target);
  Job job;
  int callbacks = 0;
  cancelled.observe_ = [&](file_ops::Checkpoint point, const std::wstring&) {
    if (point == file_ops::Checkpoint::copy_progress && ++callbacks >= 2)
      job.RequestCancel();
  };
  MemorySampler memory;
  const auto start = std::chrono::steady_clock::now();
  const BOOL copied = cancelled.StartAction(&job);
  const auto elapsed = std::chrono::steady_clock::now() - start;
  memory.Stop();
  Check(!copied && job.IsCancelled() && ReadFixture(cancel_target + L"\\large-0") == "old backup" &&
            ReadFixture(cancel_target + L"\\retain") == "retain on cancellation",
        "cancellation benchmark published or pruned output");
  const auto scans = cancelled.GetScanStatistics();
  const auto resources = file_ops::GetResourceUsage();
  std::cout << "filebench,cancellation,during-copy," << std::chrono::duration_cast<std::chrono::microseconds>(elapsed).count() << ','
            << scans.retained_records << ',' << scans.metadata_reads << ',' << scans.record_bytes << ',' << resources.peak_directory_handles
            << ',' << resources.peak_copy_stream_handles << ',' << memory.handles_ << ',' << memory.private_bytes_ << ','
            << memory.working_set_ << '\n';
}

std::wstring CrashDirectory(const char* id) {
  Check(id && *id && strlen(id) <= 64, "invalid crash fixture id");
  const std::string value(id);
  Check(value.find_first_not_of("abcdefghijklmnopqrstuvwxyz0123456789-") == std::string::npos, "unsafe crash fixture id");
  return FixtureDirectory((L"crash-" + std::wstring(value.begin(), value.end())).c_str());
}

void CrashBeforePublication(const char* id) {
  const std::wstring directory = CrashDirectory(id), path = directory + L"\\schedules.json";
  WriteFixture(path, "{\"schedules\":[]}");
  file_ops::StagedFile staged;
  Check(staged.Create(path), "crash owned output");
  DWORD written = 0;
  Check(WriteFile(staged.get(), "partial", 7, &written, nullptr) && written == 7 && staged.Flush(), "crash partial write");
  // This mode runs only in a disposable child process. Simulate abrupt process
  // loss without unwinding: a complete old JSON and an unpublished temp remain.
  Check(TerminateProcess(GetCurrentProcess(), 77), "crash fixture termination failed");
}

void CheckCrashRecovery(const char* id) {
  const std::wstring directory = CrashDirectory(id), path = directory + L"\\schedules.json";
  Check(ReadFixture(path) == "{\"schedules\":[]}", "process crash damaged published JSON");
  WIN32_FIND_DATA found = {};
  const HANDLE find = FindFirstFile((directory + L"\\bts*.tmp").c_str(), &found);
  Check(find != INVALID_HANDLE_VALUE, "crash fixture missing unpublished output");
  const std::wstring abandoned = directory + L"\\" + found.cFileName;
  FindClose(find);
  Check(ReadFixture(abandoned) == "partial", "crash temporary contents changed");
  FaultPersistence core;
  core.GetRunTimeSet()->user_data_folder_ = directory.c_str();
  SchedulesContainer schedules;
  Check(core.SerializeContainer(L"schedules", &schedules, FALSE) && core.SerializeContainer(L"schedules", &schedules, TRUE) &&
            ReadFixture(abandoned) == "partial",
        "crash recovery swept unowned temporaries or could not save");
  std::cout << "abrupt child-process loss preserved published JSON; recovery preserved abandoned temporary passed\n";
}

void TestFailureDiagnostics() {
  const std::wstring base =
      FixtureDirectory((L"diagnostics-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount())).c_str());
  WriteFixture(base + L"\\output", "previous bytes");
  ItemRoot guards;
  std::wstring canonical;
  Check(file_ops::ResolveGuarded(base, &guards, &canonical), "diagnostic parent guard");
  const HANDLE lock = CreateFile((base + L"\\output").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
  Check(lock != INVALID_HANDLE_VALUE, "diagnostic target lock");
  file_ops::StagedFile staged;
  Check(staged.Create(base + L"\\output"), "diagnostic owned output");
  const bool published = staged.Publish(base + L"\\output", &guards, FALSE);
  CloseHandle(lock);
  SetLastError(ERROR_SUCCESS);  // unrelated cleanup/reporting must not erase evidence
  const auto failure = file_ops::GetFailureDiagnostic();
  Check(!published && failure.stage && wcscmp(failure.stage, L"native_rename") == 0 &&
            (failure.error == ERROR_ACCESS_DENIED || failure.error == ERROR_SHARING_VIOLATION) &&
            std::wstring(failure.path) == base + L"\\output" && ReadFixture(base + L"\\output") == "previous bytes",
        "file failure diagnostic lost native stage/error/path");
  file_ops::ResetFailureDiagnostic();
  Check(!file_ops::GetFailureDiagnostic().stage, "file failure diagnostic did not reset");
  const HANDLE reader = CreateFile((base + L"\\output").c_str(),
                                   GENERIC_READ,
                                   FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE,
                                   nullptr,
                                   OPEN_EXISTING,
                                   0,
                                   nullptr);
  Check(reader != INVALID_HANDLE_VALUE, "mapped target fixture");
  const HANDLE mapping = CreateFileMapping(reader, nullptr, PAGE_READONLY, 0, 0, nullptr);
  Check(mapping != nullptr, "mapped target section");
  const void* view = MapViewOfFile(mapping, FILE_MAP_READ, 0, 0, 0);
  Check(view != nullptr, "mapped target view");
  {
    file_ops::StagedFile replacement;
    Check(replacement.Create(base + L"\\output"), "mapped replacement output");
    DWORD written = 0;
    Check(WriteFile(replacement.get(), "new bytes", 9, &written, nullptr) && written == 9 && replacement.Flush(),
          "mapped replacement data");
    const bool mapped_publish = replacement.Publish(base + L"\\output", &guards, FALSE);
    char old_bytes[32] = {};
    DWORD read = 0;
    const bool old_reader_valid = ReadFile(reader, old_bytes, sizeof(old_bytes), &read, nullptr) &&
                                  std::string(old_bytes, read) == "previous bytes" && memcmp(view, "previous bytes", 14) == 0;
    UnmapViewOfFile(view);
    CloseHandle(mapping);
    CloseHandle(reader);
    Check(mapped_publish && old_reader_valid, "delete-shared mapped reader blocked publication or lost its old bytes");
  }
  Check(ReadFixture(base + L"\\output") == "new bytes", "mapped-reader publication lost new output");
  file_ops::ResetFailureDiagnostic();
  std::cout << "native failure stage/error/path survive cleanup and reset passed\n";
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

int main(int argc, char** argv) {
  std::cout << std::unitbuf;
  if (!AfxWinInit(GetModuleHandle(nullptr), nullptr, GetCommandLine(), 0)) {
    return 1;
  }
  InitCommonControls();
  // Every focused/full run starts with a fresh profile, before Core construction.
  try {
    const auto profile_root = test_support::UniqueDirectory(L"profile");
    test_support::Profile profile(profile_root + L"\\profile.ini");

    struct CoreCleanup {
      ~CoreCleanup() {
        if (Core())
          DeleteCore();
      }
    } cleanup;

    NewCore();
    Check(Core()->GetLanguage()->GetLanguagesList() != FALSE, "language resources missing");
    Check(Core()->GetLanguage()->ActivateLanguage(L"English") != FALSE, "English language activation");
    Core()->GetSystemSet()->LoadSettings();
    Core()->GetInterfaceSet()->LoadSettings();
    Core()->GetInterfaceSet()->font_style_text_ = LOGFONT{};
    Core()->GetWindowsSet()->LoadSettings();
    Core()->GetSystemSet()->check_folders_size_ = FALSE;
    if (argc > 1) {
      const std::string mode(argv[1]);
      if (mode == "--file-benchmark")
        BenchmarkFileOperations();
      else if (mode == "--actions")
        RunActionTests();
      else if (mode == "--events")
        RunEventTests();
      else if (mode == "--scheduling")
        RunSchedulingTests();
      else if (mode == "--folders")
        RunFolderTests();
      else if (mode == "--services")
        RunServiceTests();
      else if (mode == "--editors")
        RunEditorTests();
      else if (mode == "--client")
        RunServiceClientTests();
      else if (mode == "--application")
        RunApplicationTests();
      else if (mode == "--sync-retry-regression")
        TestInterruptedCopyCleanup();
      else if (mode == "--shared-reader-regression")
        TestSharedReaderPublication();
      else if (mode == "--crash-stage" && argc == 3)
        CrashBeforePublication(argv[2]);
      else if (mode == "--check-crash" && argc == 3)
        CheckCrashRecovery(argv[2]);
      else if (mode == "--file-stress") {
        TestRenameApiContracts();
        TestDispositionApiContracts();
        TestSharedReaderPublication();
        TestInterruptedCopyCleanup();
        TestCommittedPublication();
        TestExclusiveNativeCopy();
        TestOwnedPersistence();
        TestAtomicArchivePublication();
        TestFileSync();
        TestNativeCopySafety();
        TestDeleteIdentitySafety();
        TestBoundedAndCancelledOperations();
        TestFileResourceBudgets();
        TestCompactManifest();
        TestFastEnumeration();
        TestSyncFileOwnership();
        TestSyncPruningSafety();
        TestFileFidelityOptions();
        TestFailureDiagnostics();
      } else
        throw std::runtime_error("unknown regression mode");
      DeleteCore();
      std::cout << "requested regression mode passed\n";
      return 0;
    }
    TestOwnership();
    RunActionTests();
    RunEventTests();
    RunSchedulingTests();
    RunFolderTests();
    RunServiceTests();
    RunEditorTests();
    RunApplicationTests();
    RunServiceClientTests();
    TestRenameApiContracts();
    TestDispositionApiContracts();
    TestSharedReaderPublication();
    TestInterruptedCopyCleanup();
    TestCommittedPublication();
    TestExclusiveNativeCopy();
    TestLanguage();
    TestStreams();
    TestJobsAndMessages();
    TestBackupProgress();
    TestCalendarAndEvents();
    TestFullBackupIntervals();
    TestPersistence();
    TestOwnedPersistence();
    TestCustomPaths();
    TestSafeTraversal();
    TestBackupResults();
    TestActionFailureChain();
    TestArchiveIsolation();
    TestAtomicArchivePublication();
    TestFileFidelityOptions();
    TestUpdaterAndHttp();
    TestUiAndActions();
    TestFileSync();
    TestNativeCopySafety();
    TestDeleteIdentitySafety();
    TestBoundedAndCancelledOperations();
    TestFailureDiagnostics();
    TestFileResourceBudgets();
    TestFastEnumeration();
    TestCompactManifest();
    BenchmarkManifestContainers();
    TestSyncFileOwnership();
    TestSyncPruningSafety();
    TestSyncOptionsAndEditing();
    TestWindowsUtilities();
    BenchmarkLookup();
    TestCoreShutdown();
    std::cout << "all regression groups passed\n";
    return 0;
  } catch (const std::exception& error) {
    std::cerr << error.what() << '\n';
    const auto failure = file_ops::GetFailureDiagnostic();
    if (failure.stage) {
      std::wcerr << L"last observed file failure (may be injected): " << failure.stage << L", win32 " << failure.error << L", attributes "
                 << failure.path_attributes << L", path " << failure.path << L'\n';
    }
    if (Core() != nullptr) {
      DeleteCore();
    }
    return 1;
  }
}
