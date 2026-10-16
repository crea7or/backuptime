#include "stdafx.h"

#include "action_tests.h"

#include <reason.h>

#include <algorithm>
#include <fstream>
#include <iostream>
#include <iterator>
#include <limits>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "7zip/CE7Zip.h"
#include "CEFile.h"
#include "action_7zip.h"
#include "action_copy.h"
#include "action_delete.h"
#include "action_execute.h"
#include "action_pause.h"
#include "action_play_sound.h"
#include "action_power.h"
#include "action_show_message.h"
#include "action_sync.h"
#include "actions_container.h"
#include "files_folder.h"
#include "job.h"
#include "test_support.h"

namespace {
const char* action_name = "registry";
size_t scenarios = 0;

void Require(bool condition, const char* message) {
  if (!condition)
    throw std::runtime_error(std::string("action test [") + action_name + "]: " + message);
}

void Scenario() {
  ++scenarios;
}

std::wstring Directory(const std::wstring& path) {
  Require(CEFile::CreateFolder(path.c_str()) != FALSE, "disposable directory creation");
  return path;
}

void Write(const std::wstring& path, const std::string& bytes) {
  std::ofstream file(path.c_str(), std::ios::binary | std::ios::trunc);
  file.write(bytes.data(), static_cast<std::streamsize>(bytes.size()));
  Require(file.good(), "disposable file write");
}

std::string Read(const std::wstring& path) {
  std::ifstream file(path.c_str(), std::ios::binary);
  Require(file.good(), "disposable file read");
  return std::string(std::istreambuf_iterator<char>(file), std::istreambuf_iterator<char>());
}

bool Exists(const std::wstring& path) {
  return GetFileAttributes(path.c_str()) != INVALID_FILE_ATTRIBUTES;
}

void Folder(FoldersContainer* folders, const std::wstring& path) {
  std::unique_ptr<FilesFolder> folder(new FilesFolder(path.c_str()));
  folder->SetContent(TRUE);
  folders->AddEntry(folder.release());
}

bool SameTime(const FILETIME& left, const FILETIME& right) {
  return CompareFileTime(&left, &right) == 0;
}

std::string Saved(Entry* entry) {
  picojson::object object;
  Require(entry->Save(object), "configuration save");
  return picojson::value(object).serialize();
}

std::vector<FoldersContainer*> FolderLists(Action* action) {
  if (auto* copy = dynamic_cast<ActionCopy*>(action))
    return {copy->GetSourceFolders(), copy->GetDestinationFolders()};
  if (auto* archive = dynamic_cast<Action7zip*>(action))
    return {archive->GetSourceFolders(), archive->GetDestinationFolders()};
  if (auto* removal = dynamic_cast<ActionDelete*>(action))
    return {removal->GetSourceFolders()};
  return {};
}

void CheckConfiguredModel(Action* action, EntryType type, const std::wstring& root) {
  Require(action && action->GetType() == type &&
              std::wstring(action->GetAlias()) == L"unit \u0414\u0430\u043d\u043d\u044b\u0435 \u4f60\u597d" &&
              std::wstring(action->GetInfo()) == L"Unicode info \u0416\r\nsecond line" &&
              std::wstring(action->GetDescription()) == L"description \u4f60\u597d" && action->IsActive() && action->IsReadOnly(),
          "configured common fields differ from independent expectations");
  const auto lists = FolderLists(action);
  for (size_t index = 0; index < lists.size(); ++index) {
    Require(lists[index]->GetEntriesCount() == 1, "configured folder count");
    auto* folder = dynamic_cast<FilesFolder*>(lists[index]->GetEntry(0));
    Require(folder && std::wstring(folder->GetAlias()) == root + L"\\model-" + std::to_wstring(index) && folder->GetContent() &&
                folder->GetFilters()->GetEntriesCount() == 1 && std::wstring(folder->GetFilters()->GetEntry(0)->GetAlias()) == L"*.txt",
            "configured nested folder/filter values");
  }
  if (auto* filter = dynamic_cast<AdvancedFilter*>(action)) {
    Require(!filter->GetOptionOnlyNewAndModified() && filter->GetOptionCopyFullSourceEveryType() == enTYPE_BACKUPS_COUNT &&
                filter->GetOptionCopyFullSourceEveryValue() == 7 && filter->GetBackupsSinceFullSource() == 2 &&
                SameTime(filter->GetTimeOfLastBackup(), FILETIME{12345678, 30000000}),
            "configured incremental policy/progress");
  }
  if (auto* copy = dynamic_cast<ActionCopy*>(action))
    Require(copy->GetVerifyContents() && copy->GetAllowDecryptedDestination(), "configured verification/EFS policies");
  if (auto* sync = dynamic_cast<ActionSync*>(action))
    Require(!sync->GetDeleteExtra() && sync->GetReplaceReadOnly(), "configured mirror policies");
  if (auto* removal = dynamic_cast<ActionDelete*>(action))
    Require(!removal->GetOptionDeleteFolders() && !removal->GetOptionDeleteReadOnly(), "configured delete policies");
  if (auto* process = dynamic_cast<ActionExecute*>(action))
    Require(std::wstring(process->GetArguments()) == L"--name \"\u0416 \u4f60\u597d\"", "configured process arguments");
  if (auto* pause = dynamic_cast<ActionPause*>(action))
    Require(pause->GetPause() == MAXDWORD, "configured pause duration");
  if (auto* power = dynamic_cast<ActionPower*>(action))
    Require(power->GetOperation() == 2 && power->IsHibernate() && power->IsForce(), "configured power options");
}

void CheckModel(EntryType type, const std::wstring& root) {
  Scenario();
  ActionsContainer factory;
  std::unique_ptr<Entry> entry(factory.GetNew(type));
  Action* action = dynamic_cast<Action*>(entry.get());
  Require(action && action->GetType() == type && *action->GetItemName(), "factory identity/localized type name");
  action->SetAlias(L"unit \u0414\u0430\u043d\u043d\u044b\u0435 \u4f60\u597d");
  action->SetInfo(L"Unicode info \u0416\r\nsecond line");
  action->SetDescription(L"description \u4f60\u597d");
  action->SetActive(TRUE);
  action->SetReadOnly(TRUE);
  action->SetListItem(42);
  const auto folders = FolderLists(action);
  for (size_t i = 0; i < folders.size(); ++i) {
    Folder(folders[i], root + L"\\model-" + std::to_wstring(i));
    auto* folder = dynamic_cast<FilesFolder*>(folders[i]->GetEntry(0));
    std::unique_ptr<Filter> filter(new Filter);
    filter->SetAlias(L"*.txt");
    folder->GetFilters()->AddEntry(filter.release());
  }
  if (auto* filter = dynamic_cast<AdvancedFilter*>(action)) {
    filter->SetOptionOnlyNewAndModified(FALSE);
    filter->SetOptionCopyFullSourceEveryType(enTYPE_BACKUPS_COUNT);
    filter->SetOptionCopyFullSourceEveryValue(7);
    filter->SetBackupsSinceFullSource(2);
    FILETIME progress = {12345678, 30000000};
    filter->SetTimeOfLastBackup(&progress);
  }
  if (auto* copy = dynamic_cast<ActionCopy*>(action)) {
    copy->SetVerifyContents(TRUE);
    copy->SetAllowDecryptedDestination(TRUE);
  }
  if (auto* sync = dynamic_cast<ActionSync*>(action)) {
    sync->SetDeleteExtra(FALSE);
    sync->SetReplaceReadOnly(TRUE);
  }
  if (auto* removal = dynamic_cast<ActionDelete*>(action)) {
    removal->SetOptionDeleteFolders(FALSE);
    removal->SetOptionDeleteReadOnly(FALSE);
  }
  if (auto* process = dynamic_cast<ActionExecute*>(action))
    process->SetArguments(L"--name \"\u0416 \u4f60\u597d\"");
  if (auto* pause = dynamic_cast<ActionPause*>(action))
    pause->SetPause(MAXDWORD);
  if (auto* power = dynamic_cast<ActionPower*>(action)) {
    power->SetOperation(2);
    power->SetHibernate(TRUE);
    power->SetForce(TRUE);
  }
  const std::string before = Saved(action);
  CheckConfiguredModel(action, type, root);
  std::unique_ptr<Entry> clone(action->GetNewCopy());
  Require(clone && clone.get() != action && clone->GetType() == type && clone->GetListItem() == -1 && Saved(clone.get()) == before,
          "deep clone lost configuration or retained a UI observer");
  CheckConfiguredModel(dynamic_cast<Action*>(clone.get()), type, root);
  clone->SetAlias(L"changed clone");
  for (auto* list : FolderLists(dynamic_cast<Action*>(clone.get()))) {
    auto* folder = dynamic_cast<FilesFolder*>(list->GetEntry(0));
    folder->SetAlias(L"changed folder");
    folder->GetFilters()->GetEntry(0)->SetAlias(L"changed filter");
  }
  Require(Saved(action) == before, "clone modification changed original configuration");
  picojson::object object;
  Require(action->Save(object), "round-trip save");
  std::unique_ptr<Entry> loaded(factory.GetNew(type));
  Require(loaded->Load(object) && Saved(loaded.get()) == before, "Unicode/options/folders JSON round trip");
  CheckConfiguredModel(dynamic_cast<Action*>(loaded.get()), type, root);
  object["active"] = picojson::value(std::string("not a boolean"));
  Require(!loaded->Load(object) && Saved(loaded.get()) == before, "malformed base fields loaded or changed configuration");
}

void TestCopy(const std::wstring& root) {
  const auto from = Directory(root + L"\\source"), to = Directory(root + L"\\target");
  Directory(from + L"\\nested");
  Write(from + L"\\file.txt", "source bytes");
  Write(from + L"\\nested\\\u4f60\u597d.txt", "nested bytes");
  Write(to + L"\\file.txt", "old backup");
  ActionCopy copy;
  Folder(copy.GetSourceFolders(), from);
  Folder(copy.GetDestinationFolders(), to);
  copy.SetOptionOnlyNewAndModified(FALSE);
  Scenario();
  Require(copy.StartAction(nullptr) && Read(to + L"\\file.txt") == "source bytes" &&
              Read(to + L"\\nested\\\u4f60\u597d.txt") == "nested bytes" && Read(from + L"\\file.txt") == "source bytes",
          "copy contents/recursion/source preservation");
  const FILETIME progress = copy.GetTimeOfLastBackup();
  Require(progress.dwLowDateTime || progress.dwHighDateTime, "successful copy did not publish progress");
  Scenario();
  {
    file_ops::FileHandle lock(CreateFile((to + L"\\file.txt").c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr));
    Require(lock.get() != INVALID_HANDLE_VALUE, "copy lock fixture");
    Require(!copy.StartAction(nullptr) && SameTime(progress, copy.GetTimeOfLastBackup()), "failed copy advanced progress");
  }
  Require(Read(to + L"\\file.txt") == "source bytes", "failed copy changed previous target");
  Scenario();
  Job cancelled;
  cancelled.RequestCancel();
  Write(from + L"\\file.txt", "cancelled new bytes");
  Require(!copy.StartAction(&cancelled) && SameTime(progress, copy.GetTimeOfLastBackup()) && Read(to + L"\\file.txt") == "source bytes",
          "cancelled copy touched target/progress");
  Scenario();
  ActionCopy overlap;
  Folder(overlap.GetSourceFolders(), from);
  Folder(overlap.GetDestinationFolders(), from + L"\\inside");
  Require(!overlap.StartAction(nullptr) && !Exists(from + L"\\inside"), "copy accepted overlapping roots");
}

void TestSync(const std::wstring& root) {
  const auto from = Directory(root + L"\\source"), to = Directory(root + L"\\target");
  Write(from + L"\\file.txt", "authoritative source");
  Write(to + L"\\file.txt", "target edits");
  Write(to + L"\\extra.txt", "extra");
  ActionSync sync;
  Folder(sync.GetSourceFolders(), from);
  Folder(sync.GetDestinationFolders(), to);
  Scenario();
  Require(sync.StartAction(nullptr) && Read(to + L"\\file.txt") == "authoritative source" && !Exists(to + L"\\extra.txt") &&
              Read(from + L"\\file.txt") == "authoritative source",
          "one-way mirror/copy/delete-extra");
  Scenario();
  sync.SetDeleteExtra(FALSE);
  Write(to + L"\\extra.txt", "retain");
  Require(sync.StartAction(nullptr) && Read(to + L"\\extra.txt") == "retain", "disabled pruning deleted extra");
  const FILETIME progress = sync.GetTimeOfLastBackup();
  Scenario();
  sync.SetDeleteExtra(TRUE);
  Write(from + L"\\file.txt", "updated source with a different length");
  {
    file_ops::FileHandle lock(CreateFile((from + L"\\file.txt").c_str(), GENERIC_READ, 0, nullptr, OPEN_EXISTING, 0, nullptr));
    Require(lock.get() != INVALID_HANDLE_VALUE, "sync source lock fixture");
    Require(!sync.StartAction(nullptr) && SameTime(progress, sync.GetTimeOfLastBackup()), "failed sync advanced progress");
  }
  Require(Read(to + L"\\extra.txt") == "retain" && Read(to + L"\\file.txt") == "authoritative source", "failed sync copied/pruned");
  Scenario();
  Job cancelled;
  cancelled.RequestCancel();
  Require(!sync.StartAction(&cancelled) && Exists(to + L"\\extra.txt") && SameTime(progress, sync.GetTimeOfLastBackup()),
          "cancelled sync changed target/progress");
  Scenario();
  Folder(sync.GetSourceFolders(), Directory(root + L"\\second-source"));
  Require(!sync.StartAction(nullptr) && Exists(to + L"\\extra.txt"), "sync accepted multiple sources");
}

class DeleteStatistics : public ActionDelete {
 public:

  bool Empty() const {
    return copied_files_ == 0 && skipped_files_ == 0 && copied_bytes_ == 0;
  }
};

void TestDelete(const std::wstring& root) {
  Scenario();
  DeleteStatistics fresh;
  Require(fresh.Empty(), "uncalculated delete statistics are not initialized for cloning");
  for (int folders = 0; folders < 2; ++folders) {
    Scenario();
    const auto source = Directory(root + L"\\folders-" + std::to_wstring(folders));
    Directory(source + L"\\nested\\empty");
    Write(source + L"\\nested\\file.txt", "delete fixture");
    ActionDelete removal;
    removal.SetOptionDeleteFolders(folders != 0);
    Folder(removal.GetSourceFolders(), source);
    Require(removal.StartAction(nullptr) && !Exists(source + L"\\nested\\file.txt") && Exists(source + L"\\nested") == (folders == 0) &&
                Exists(source),
            "delete files/folders option or selected root preservation");
  }
  const auto source = Directory(root + L"\\readonly");
  const auto file = source + L"\\file.txt";
  Write(file, "readonly bytes");
  Require(SetFileAttributes(file.c_str(), FILE_ATTRIBUTE_READONLY), "readonly delete fixture");
  ActionDelete removal;
  Folder(removal.GetSourceFolders(), source);
  removal.SetOptionDeleteReadOnly(FALSE);
  Scenario();
  Require(!removal.StartAction(nullptr) && Read(file) == "readonly bytes" && (GetFileAttributes(file.c_str()) & FILE_ATTRIBUTE_READONLY),
          "delete ignored read-only policy");
  Scenario();
  removal.SetOptionDeleteReadOnly(TRUE);
  Require(removal.StartAction(nullptr) && !Exists(file), "enabled read-only deletion failed");
  Scenario();
  Write(file, "cancelled deletion");
  Job cancelled;
  cancelled.RequestCancel();
  Require(!removal.StartAction(&cancelled) && Read(file) == "cancelled deletion", "cancelled delete removed file");
  Scenario();
  ActionDelete missing;
  Folder(missing.GetSourceFolders(), root + L"\\missing-source");
  Require(!missing.StartAction(nullptr), "missing delete source reported success");
}

class ArchiveSpy : public Action7zip {
 public:

  bool succeed_ = true, create_output_ = true;
  int calls_ = 0;
  std::vector<int> queued_;
  std::wstring output_;

 protected:

  BOOL WriteArchive(CE7Zip* archive, LPCWSTR path) override {
    ++calls_;
    queued_.push_back(archive->GetFileCount());
    output_ = path;
    if (!succeed_)
      return FALSE;
    if (create_output_)
      Write(path, "mock archive bytes");
    return TRUE;
  }
};

void TestArchive(const std::wstring& root) {
  const auto from = Directory(root + L"\\source"), to = Directory(root + L"\\target");
  Write(from + L"\\file.txt", "archive input");
  ArchiveSpy archive;
  Folder(archive.GetSourceFolders(), from);
  Folder(archive.GetDestinationFolders(), to);
  archive.SetOptionOnlyNewAndModified(FALSE);
  archive.SetInfo(L"unit-archive");
  Scenario();
  Require(archive.StartAction(nullptr) && archive.calls_ == 1 && archive.queued_.back() == 1 &&
              archive.output_ == to + L"\\unit-archive.7z" && Read(archive.output_) == "mock archive bytes",
          "archive input queue/name/writer dispatch");
  const FILETIME progress = archive.GetTimeOfLastBackup();
  Scenario();
  archive.succeed_ = false;
  Require(!archive.StartAction(nullptr) && archive.calls_ == 2 && SameTime(progress, archive.GetTimeOfLastBackup()) &&
              Read(to + L"\\unit-archive.7z") == "mock archive bytes",
          "writer failure advanced archive progress/damaged previous output");
  Scenario();
  archive.succeed_ = true;
  archive.create_output_ = false;
  archive.SetInfo(L"missing-output");
  Require(!archive.StartAction(nullptr) && SameTime(progress, archive.GetTimeOfLastBackup()), "missing archive output reported success");
  Scenario();
  const int calls = archive.calls_;
  Job cancelled;
  cancelled.RequestCancel();
  Require(!archive.StartAction(&cancelled) && archive.calls_ == calls && SameTime(progress, archive.GetTimeOfLastBackup()),
          "cancelled archive invoked writer/advanced progress");
  Scenario();
  archive.create_output_ = true;
  archive.SetInfo(L"");
  Require(archive.StartAction(nullptr) && archive.output_ == to + L"\\Untitled.7z", "empty archive name fallback");
  Require(Read(from + L"\\file.txt") == "archive input", "archive action changed source");
}

class ProcessSpy : public ActionExecute {
 public:

  INT_PTR result_ = 33;
  int calls_ = 0;
  std::wstring path_, arguments_;

 protected:

  HINSTANCE LaunchProcess() override {
    ++calls_;
    path_ = GetInfo();
    arguments_ = GetArguments();
    return reinterpret_cast<HINSTANCE>(result_);
  }
};

void TestExecute(const std::wstring&) {
  const INT_PTR results[] = {0, 2, 5, 31, 32, 33, static_cast<INT_PTR>(0x100000001ULL)};
  for (INT_PTR result : results) {
    Scenario();
    ProcessSpy process;
    process.SetInfo(L"C:\\unit path\\\u4f60\u597d.exe");
    process.SetArguments(L"--name \"\u0416 \u4f60\u597d\"");
    process.result_ = result;
    Require((process.StartAction(nullptr) != FALSE) == (result > 32) && process.calls_ == 1 && process.path_ == process.GetInfo() &&
                process.arguments_ == process.GetArguments(),
            "launch error/boundary/x64 result or Unicode arguments");
  }
}

class PauseSpy : public ActionPause {
 public:

  std::vector<DWORD> waits_;
  Job* cancel_job_ = nullptr;
  size_t cancel_after_ = 0;

 protected:

  void WaitInterval(DWORD milliseconds) override {
    waits_.push_back(milliseconds);
    if (cancel_job_ && waits_.size() == cancel_after_)
      cancel_job_->RequestCancel();
  }
};

void TestPause(const std::wstring&) {
  for (DWORD duration : {DWORD(0), DWORD(1), DWORD(49), DWORD(50), DWORD(51), DWORD(125)}) {
    Scenario();
    PauseSpy pause;
    pause.SetPause(duration);
    Require(pause.StartAction(nullptr), "finite pause failed");
    DWORD total = 0;
    for (DWORD wait : pause.waits_) {
      Require(wait > 0 && wait <= 50, "pause used an unbounded wait");
      total += wait;
    }
    Require(total == duration && pause.waits_.size() == (duration + 49) / 50, "pause rounded or lost requested time");
  }
  for (DWORD duration : {DWORD(0), std::numeric_limits<DWORD>::max()}) {
    Scenario();
    Job cancelled;
    cancelled.RequestCancel();
    PauseSpy pause;
    pause.SetPause(duration);
    Require(!pause.StartAction(&cancelled) && pause.waits_.empty(), "pre-cancelled pause waited or reported success");
  }
  Scenario();
  Job job;
  PauseSpy pause;
  pause.SetPause(MAXDWORD);
  pause.cancel_job_ = &job;
  pause.cancel_after_ = 2;
  Require(!pause.StartAction(&job) && pause.waits_ == std::vector<DWORD>({50, 50}), "pause did not stop between bounded waits");
}

class SoundSpy : public ActionPlaySound {
 public:

  BOOL result_ = TRUE;
  int calls_ = 0;
  DWORD flags_ = 0;
  std::wstring path_;

 protected:

  BOOL PlayFile(LPCWSTR file, DWORD requested_flags) override {
    ++calls_;
    path_ = file;
    flags_ = requested_flags;
    return result_;
  }
};

class TailAction : public ActionPause {
 public:

  int calls_ = 0;

  BOOL StartAction(const Job*) override {
    ++calls_;
    return TRUE;
  }
};

void TestSound(const std::wstring&) {
  for (BOOL result : {FALSE, TRUE}) {
    Scenario();
    SoundSpy sound;
    sound.result_ = result;
    sound.SetInfo(L"C:\\unit sound\\\u0416\u4f60\u597d.wav");
    Require(sound.StartAction(nullptr) == result && sound.calls_ == 1 && sound.path_ == sound.GetInfo() &&
                sound.flags_ == (SND_ASYNC | SND_FILENAME),
            "sound ignored backend result or filename/async flags");
  }
  Scenario();
  ActionsContainer chain;
  auto* sound = new SoundSpy;
  sound->result_ = FALSE;
  auto* tail = new TailAction;
  chain.AddEntry(sound);
  chain.AddEntry(tail);
  Job job;
  chain.StartActions(&job);
  Require(sound->calls_ == 1 && tail->calls_ == 0, "sound failure did not stop subsequent actions");
}

class MessageSpy : public ActionShowMessage {
 public:

  int result_ = IDOK;
  std::vector<int> order_;
  std::wstring text_;

 protected:

  void RequestMainWindow() override {
    order_.push_back(1);
  }

  int DisplayMessage(LPCWSTR value) override {
    order_.push_back(2);
    text_ = value;
    return result_;
  }
};

class NoWindowMessage : public ActionShowMessage {
 public:

  int calls_ = 0;

 protected:

  int DisplayMessage(LPCWSTR) override {
    ++calls_;
    return IDOK;
  }
};

void TestMessage(const std::wstring&) {
  for (int result : {0, IDOK}) {
    Scenario();
    MessageSpy message;
    message.SetInfo(L"\u0416\u4f60\u597d\r\nsecond line");
    message.result_ = result;
    Require((message.StartAction(nullptr) != FALSE) == (result != 0) && message.text_ == message.GetInfo() &&
                message.order_ == std::vector<int>({1, 2}),
            "message text, window/presentation order or backend result");
  }
  Scenario();
  {
    struct MainWindowRestore {
      CWinThread* thread = AfxGetThread();
      CWnd* window = thread->m_pMainWnd;

      ~MainWindowRestore() {
        thread->m_pMainWnd = window;
      }
    } restore;

    restore.thread->m_pMainWnd = nullptr;
    NoWindowMessage message;
    Require(message.StartAction(nullptr) && message.calls_ == 1, "missing main window prevented safe message dispatch");
  }
  Scenario();
  ActionsContainer chain;
  auto* message = new MessageSpy;
  message->result_ = 0;
  auto* tail = new TailAction;
  chain.AddEntry(message);
  chain.AddEntry(tail);
  Job job;
  chain.StartActions(&job);
  Require(message->order_.size() == 2 && tail->calls_ == 0, "message failure did not stop subsequent actions");
}

class PowerSpy : public ActionPower {
 public:

  BOOL ready_ = TRUE, succeed_ = TRUE;
  int preparations_ = 0, exits_ = 0, hibernates_ = 0;
  UINT flags_ = 0;
  DWORD reason_ = 0;
  BOOL forced_ = FALSE;
  Job* cancel_after_prepare_ = nullptr;

 protected:

  BOOL PreparePowerAction() override {
    ++preparations_;
    if (ready_)
      Core()->GetRunTimeSet()->shutdown_in_progress_ = TRUE;
    if (cancel_after_prepare_)
      cancel_after_prepare_->RequestCancel();
    return ready_;
  }

  BOOL RequestExit(UINT value, DWORD why) override {
    ++exits_;
    flags_ = value;
    reason_ = why;
    return succeed_;
  }

  BOOL RequestHibernate(BOOL force) override {
    ++hibernates_;
    forced_ = force;
    return succeed_;
  }
};

void TestPower(const std::wstring&) {
  struct SilentRestore {
    BOOL previous = Core()->GetRunTimeSet()->shutdown_in_progress_;

    ~SilentRestore() {
      Core()->GetRunTimeSet()->shutdown_in_progress_ = previous;
    }
  } restore;

  Scenario();
  Job cancelled;
  cancelled.RequestCancel();
  PowerSpy before;
  Require(!before.StartAction(&cancelled) && before.preparations_ == 0 && before.exits_ == 0 && before.hibernates_ == 0,
          "cancelled power action reached preparation or OS backend");
  Scenario();
  Job cancelling;
  PowerSpy prepared;
  prepared.cancel_after_prepare_ = &cancelling;
  Require(!prepared.StartAction(&cancelling) && prepared.preparations_ == 1 && prepared.exits_ == 0 && prepared.hibernates_ == 0 &&
              !Core()->GetRunTimeSet()->shutdown_in_progress_,
          "cancellation after power preparation was ignored or retained silent shutdown");

  const UINT modes[] = {EWX_SHUTDOWN, EWX_REBOOT, EWX_LOGOFF};
  for (UINT operation = 0; operation < 3; ++operation) {
    for (BOOL force : {FALSE, TRUE}) {
      Scenario();
      PowerSpy power;
      power.SetOperation(operation);
      power.SetForce(force);
      Require(power.StartAction(nullptr) && power.preparations_ == 1 && power.exits_ == 1 && power.hibernates_ == 0 &&
                  power.flags_ == (modes[operation] | (force ? EWX_FORCE : 0)) &&
                  power.reason_ == (SHTDN_REASON_MAJOR_APPLICATION | SHTDN_REASON_MINOR_OTHER | SHTDN_REASON_FLAG_PLANNED),
              "shutdown/reboot/logoff/force/reason dispatch");
    }
  }
  for (BOOL force : {FALSE, TRUE}) {
    Scenario();
    PowerSpy power;
    power.SetHibernate(TRUE);
    power.SetForce(force);
    Require(power.StartAction(nullptr) && power.preparations_ == 1 && power.exits_ == 0 && power.hibernates_ == 1 && power.forced_ == force,
            "hibernate dispatch/force");
  }
  Scenario();
  PowerSpy unprepared;
  unprepared.ready_ = FALSE;
  Require(!unprepared.StartAction(nullptr) && unprepared.preparations_ == 1 && unprepared.exits_ == 0 && unprepared.hibernates_ == 0,
          "power request ran after preparation failed");
  for (BOOL hibernate : {FALSE, TRUE}) {
    Scenario();
    PowerSpy failed;
    failed.SetHibernate(hibernate);
    failed.succeed_ = FALSE;
    Require(!failed.StartAction(nullptr) && !Core()->GetRunTimeSet()->shutdown_in_progress_ && failed.exits_ + failed.hibernates_ == 1,
            "power API failure did not restore shutdown-silent state");
  }
  for (UINT operation : {UINT(3), std::numeric_limits<UINT>::max()}) {
    Scenario();
    PowerSpy invalid;
    invalid.SetOperation(operation);
    Require(!invalid.StartAction(nullptr) && invalid.preparations_ == 0 && invalid.exits_ == 0 && invalid.hibernates_ == 0,
            "invalid power operation reached a backend");
  }
}
}  // namespace

void RunActionTests() {
  struct SettingsRestore {
    BOOL calculate_sizes = Core()->GetSystemSet()->check_folders_size_;

    ~SettingsRestore() {
      Core()->GetSystemSet()->check_folders_size_ = calculate_sizes;
    }
  } restore;

  Core()->GetSystemSet()->check_folders_size_ = FALSE;
  scenarios = 0;
  action_name = "registry";
  const auto root = test_support::UniqueDirectory(L"actions");

  struct ActionCase {
    EntryType type;
    const char* name;
    void (*run)(const std::wstring&);
  };

  const ActionCase cases[] = {{TYPE_ACTION_COPY, "copy", TestCopy},
                              {TYPE_ACTION_SYNC, "sync", TestSync},
                              {TYPE_ACTION_DELETE, "delete", TestDelete},
                              {TYPE_ACTION_7ZIP, "archive", TestArchive},
                              {TYPE_ACTION_EXECUTE, "execute", TestExecute},
                              {TYPE_ACTION_PAUSE, "pause", TestPause},
                              {TYPE_ACTION_PLAYSOUND, "sound", TestSound},
                              {TYPE_ACTION_SHOWMESSAGE, "message", TestMessage},
                              {TYPE_ACTION_POWER, "power", TestPower}};
  ActionsContainer factory;
  size_t discovered = 0;
  for (int id = 0; id <= 0xFF; ++id) {
    std::unique_ptr<Entry> entry(factory.GetNew(static_cast<EntryType>(id)));
    if (!entry)
      continue;
    Require(dynamic_cast<Action*>(entry.get()) != nullptr && std::any_of(std::begin(cases),
                                                                         std::end(cases),
                                                                         [&](const ActionCase& row) {
                                                                           return row.type == entry->GetType();
                                                                         }),
            "factory action has no focused tests");
    ++discovered;
  }
  Require(discovered == _countof(cases), "action test catalog differs from factory");
  for (const auto& row : cases) {
    action_name = row.name;
    const size_t before = scenarios;
    const auto directory = Directory(root + L"\\" + std::to_wstring(row.type));
    CheckModel(row.type, directory);
    row.run(directory);
    std::cout << "action " << row.name << ": " << scenarios - before << " model/execution scenarios passed\n";
  }
  std::cout << "all " << discovered << " action types passed " << scenarios
            << " scenarios; process/power/audio/modal UI/wait backends mocked\n";
}
