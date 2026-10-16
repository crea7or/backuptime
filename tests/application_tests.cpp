#include "stdafx.h"

#include "application_tests.h"

#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "AboutDlg.h"
#include "BackUpDlg.h"
#include "CEHTTPReader.h"
#include "CESettingsRunTime.h"
#include "CEUpdaterDlg.h"
#include "action_pause.h"
#include "application_instance.h"
#include "core_object.h"
#include "test_support.h"

namespace {
size_t scenarios = 0;

void Require(bool value, const char* message) {
  if (!value)
    throw std::runtime_error(std::string("application test: ") + message);
}

void Scenario() {
  ++scenarios;
}

std::wstring Directory(const std::wstring& path) {
  Require(CEFile::CreateFolder(path.c_str()), "fixture directory");
  return path;
}

using test_support::Profile;

class Runtime : public CESettingsRunTime {
 public:

  std::wstring root_;
  bool fail_ = false;
  int privilege_calls_ = 0;

 protected:

  HRESULT ReadKnownFolder(int folder, CString* path) override {
    if (fail_)
      return E_FAIL;
    *path = (root_ + ((folder & 0xFF) == CSIDL_APPDATA ? L"\\AppData" : L"\\Documents")).c_str();
    return S_OK;
  }

  BOOL EnableShutdownPrivilege() override {
    ++privilege_calls_;
    return FALSE;
  }
};

class Startup : public CoreObject {
 public:

  std::wstring root_;
  bool runtime_ok_ = true;
  BOOL power_ = FALSE;
  BOOL profile_ok_ = TRUE;
  int runtime_calls_ = 0;
  int profile_calls_ = 0;
  std::vector<std::wstring> errors_;

 protected:

  BOOL LoadRuntimeSettings() override {
    ++runtime_calls_;
    GetRunTimeSet()->user_data_folder_ = root_.c_str();
    GetRunTimeSet()->shutdown_privilege_available_ = power_;
    return runtime_ok_;
  }

  BOOL SaveProfileSettings() override {
    ++profile_calls_;
    return profile_ok_;
  }

  void StartupError(LPCWSTR message) override {
    errors_.emplace_back(message);
  }
};

void TestStartup(const std::wstring& root) {
  Profile profile(root + L"\\profile.ini");
  Scenario();
  const std::wstring name =
      L"Local\\BackUpTimeUnitInstance-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount64());
  {
    ApplicationInstance first(name.c_str());
    ApplicationInstance second(name.c_str());
    Require(first.IsOwner() && !second.IsOwner(), "single-instance admission");
  }
  ApplicationInstance recovered(name.c_str());
  Require(recovered.IsOwner(), "instance mutex was not released at shutdown");
  ApplicationInstance invalid(L"Local\\BackUpTimeUnitMissingNamespace\\invalid");
  Require(!invalid.IsOwner(), "failed instance mutex admitted application");
  Scenario();
  Runtime runtime;
  runtime.root_ = root;
  Require(runtime.LoadSettings() && runtime.privilege_calls_ == 1 && !runtime.shutdown_privilege_available_ &&
              runtime.user_data_folder_ == (root + L"\\AppData\\CEZEO software\\BackUpTime\\").c_str() &&
              runtime.my_documents_path_ == (root + L"\\Documents").c_str() &&
              runtime.executable_path_ == runtime.application_path_ + L"BackUp.exe" && CEFile::IsExist(runtime.user_data_folder_),
          "runtime known folders/executable/privilege boundary");
  Scenario();
  Runtime missing;
  missing.root_ = root;
  missing.fail_ = true;
  Require(!missing.LoadSettings() && missing.user_data_folder_.IsEmpty(), "missing known-folder provider did not fail safely");
  for (BOOL power : {FALSE, TRUE}) {
    Scenario();
    Startup startup;
    startup.root_ = Directory(root + (power ? L"\\with-power" : L"\\without-power"));
    startup.power_ = power;
    Require(startup.Start() && startup.errors_.empty() && startup.runtime_calls_ == 1 &&
                startup.GetActions()->GetEntriesCount() == (power ? 9 : 8) && startup.GetEvents()->GetEntriesCount() == 2,
            "startup catalogs/privilege policy");
    Require(startup.GetActions()->GetEntry(0)->GetType() == TYPE_ACTION_COPY &&
                startup.GetActions()->GetEntry(1)->GetType() == TYPE_ACTION_SYNC &&
                startup.GetEvents()->GetEntry(0)->GetType() == TYPE_EVENT_TIME &&
                startup.GetEvents()->GetEntry(1)->GetType() == TYPE_EVENT_DEVICE,
            "startup catalog ordering");
    const EntryType actions[] = {TYPE_ACTION_COPY,
                                 TYPE_ACTION_SYNC,
                                 TYPE_ACTION_7ZIP,
                                 TYPE_ACTION_EXECUTE,
                                 TYPE_ACTION_SHOWMESSAGE,
                                 TYPE_ACTION_PLAYSOUND,
                                 TYPE_ACTION_PAUSE,
                                 TYPE_ACTION_DELETE,
                                 TYPE_ACTION_POWER};
    for (int index = 0; index < startup.GetActions()->GetEntriesCount(); ++index)
      Require(startup.GetActions()->GetEntry(index)->GetType() == actions[index], "complete startup action catalog/order");
  }
  Scenario();
  Startup failed;
  failed.root_ = root;
  failed.runtime_ok_ = false;
  Require(!failed.Start() && failed.GetActions()->GetEntriesCount() == 0, "runtime failure continued startup");
  Scenario();
  Require(AfxGetApp()->WriteProfileString(L"Interface Settings", L"m_csLanguage", L"missing-language"), "language fallback fixture");
  Startup fallback;
  fallback.root_ = Directory(root + L"\\fallback");
  Require(fallback.Start() && fallback.errors_.empty(), "missing preferred language did not fall back");
  Scenario();
  Startup corrupt;
  corrupt.root_ = Directory(root + L"\\corrupt");
  const auto corrupt_path = corrupt.root_ + L"\\schedules.json";
  test_support::Write(corrupt_path, "{");
  Require(!corrupt.Start() && corrupt.errors_.size() == 1 && !corrupt.SaveSettings() && test_support::Read(corrupt_path) == "{",
          "corrupt startup data loaded or overwritten");
  Scenario();
  Startup save;
  save.root_ = Directory(root + L"\\save");
  save.GetRunTimeSet()->user_data_folder_ = save.root_.c_str();
  save.profile_ok_ = FALSE;
  Require(!save.SaveSettings() && save.profile_calls_ == 1 && CEFile::IsExist((save.root_ + L"\\schedules.json").c_str()) &&
              CEFile::IsExist((save.root_ + L"\\messages.json").c_str()),
          "profile failure skipped independent JSON saves or reported success");
  save.profile_ok_ = TRUE;
  Require(save.SaveSettings(), "settings save recovery");
  Scenario();
  Startup client;
  client.SetClientOnly();
  client.root_ = Directory(root + L"\\service-client");
  const auto legacy_schedules = client.root_ + L"\\schedules.json", legacy_messages = client.root_ + L"\\messages.json";
  test_support::Write(legacy_schedules, "legacy data preserved");
  test_support::Write(legacy_messages, "legacy history preserved");
  Require(client.Start() && client.ClientOnly() && client.GetSchedules()->GetEntriesCount() == 0 &&
              client.GetActions()->GetEntriesCount() == 9 && client.SaveSettings() && client.profile_calls_ == 1 &&
              test_support::Read(legacy_schedules) == "legacy data preserved" &&
              test_support::Read(legacy_messages) == "legacy history preserved",
          "service client startup/save touched legacy data or hid policy-gated power editor");
  Scenario();
  Runtime client_runtime;
  client_runtime.root_ = root;
  client_runtime.client_only_ = true;
  Require(client_runtime.LoadSettings() && client_runtime.privilege_calls_ == 0 && !client_runtime.shutdown_privilege_available_,
          "service client enabled local shutdown privilege");
  Scenario();
  const auto original = CEFile::GetCurrentFolder();

  struct DirectoryRestore {
    CString path;

    ~DirectoryRestore() {
      SetCurrentDirectory(path);
    }
  } restore{original};

  const auto empty = Directory(root + L"\\no-languages");
  Require(SetCurrentDirectory(empty.c_str()), "empty language directory fixture");
  Startup no_language;
  no_language.root_ = root;
  Require(!no_language.Start() && no_language.errors_.size() == 1, "missing languages did not report startup failure");
}

CompactTime FixedTime() {
  CompactTime time(0);
  Require(time.SetFromMinutes(36543675), "fixed tick");
  return time;
}

class UISchedule : public Schedule {
 public:

  int calls_ = 0;
  bool accept_ = true;
  bool fail_ = false;

 protected:

  BOOL SubmitJob() override {
    ++calls_;
    if (fail_)
      throw std::runtime_error("injected UI admission exception");
    return accept_;
  }
};

class MainWindow : public CBackUpDlg {
 public:

  int saves_ = 0, polls_ = 0, stops_ = 0, minimized_ = 0, shown_ = 0, questions_ = 0;
  int jobs_ = 0;
  BOOL confirm_ = FALSE;
  bool reenter_ = false;
  std::wstring help_;
  int tray_adds_ = 0, tray_modifies_ = 0, tray_deletes_ = 0;
  HWND shell_ = reinterpret_cast<HWND>(1);

  ~MainWindow() override {
    if (::IsWindow(GetSafeHwnd())) {
      schedules_list_.DeleteAllItems();
      actions_list_.DeleteAllItems();
      messages_list_.DeleteAllItems();
      DestroyWindow();
    }
  }

  void Tab(int index) {
    tab_ctrl_.SetCurSel(index);
    ChangeTab(index);
  }

  CEListCtrl* Current() {
    return GetCurrentListCtrl();
  }

  void Selection() {
    ChangeListSelection();
  }

  void Run() {
    OnButtonRunnow();
  }

  void Tick() {
    OnTimer(0);
  }

  void Device(UINT message, const DEV_BROADCAST_HDR* header) {
    OnDeviceChange(message, reinterpret_cast<LPARAM>(header));
  }

  BOOL Exit() {
    return OnQueryEndSession();
  }

  bool TimerAllowed() const {
    return allow_timer_ != FALSE;
  }

  void Help() {
    OnButtonHelp();
  }

  void RunAll() {
    RunAllSchedules();
  }

 protected:

  BOOL OnInitDialog() override {
    // Bind real resources and lists; host/tray/device-registration startup is
    // outside this hidden coordinator fixture.
    CEResizeDialog::OnInitDialog();
    for (int index = 0; index < 3; ++index)
      tab_ctrl_.InsertItem(index, L"fixture tab");
    Core()->GetSchedules()->AddListCtrlColumns(&schedules_list_, FALSE);
    Core()->GetSchedules()->AddItemsToListCtrl(&schedules_list_);
    Core()->GetActions()->AddListCtrlColumns(&actions_list_, FALSE);
    Core()->GetActions()->AddItemsToListCtrl(&actions_list_);
    Core()->GetMessages()->AddListCtrlColumns(&messages_list_, FALSE);
    device_events_ = DeviceEventDispatcher([](const std::wstring&, std::wstring* name) {
      *name = L"fixture volume";
      return true;
    });
    timer_ = 0;
    tray_icon_type_ = FALSE;
    Tab(0);
    return TRUE;
  }

  BOOL SaveApplicationSettings() override {
    ++saves_;
    return TRUE;
  }

  EventData ReadTimerEvent() override {
    EventData data;
    data.type = TYPE_EVENT_TIME;
    data.time = FixedTime();
    return data;
  }

  void PollUpdater() override {
    ++polls_;
    if (reenter_) {
      reenter_ = false;
      Tick();
    }
  }

  void StopUpdater() override {
    ++stops_;
  }

  int JobCount() override {
    return jobs_;
  }

  BOOL ConfirmBusyExit() override {
    ++questions_;
    return confirm_;
  }

  void MinimizeAppWindow() override {
    ++minimized_;
  }

  void ShowAppWindow() override {
    ++shown_;
  }

  void OpenHelpPage(LPCWSTR path) override {
    help_ = path;
  }

  HWND ShellTrayWindow() override {
    return shell_;
  }

  void UpdateTray(DWORD command, HICON, LPCWSTR) override {
    if (command == NIM_ADD)
      ++tray_adds_;
    if (command == NIM_MODIFY)
      ++tray_modifies_;
    if (command == NIM_DELETE)
      ++tray_deletes_;
  }
};

template <class Dialog>
void Open(Dialog* window) {
  const auto resource = FindResource(AfxGetResourceHandle(), MAKEINTRESOURCE(Dialog::IDD), RT_DIALOG);
  Require(resource != nullptr, "main dialog resource");
  const auto size = SizeofResource(AfxGetResourceHandle(), resource);
  const auto* data = static_cast<const BYTE*>(LockResource(LoadResource(AfxGetResourceHandle(), resource)));
  Require(data && size >= 16, "truncated main dialog resource");
  std::vector<BYTE> bytes(data, data + size);
  const size_t offset = *reinterpret_cast<const WORD*>(data + 2) == 0xFFFF ? 12 : 0;
  *reinterpret_cast<DWORD*>(bytes.data() + offset) &= ~DWORD(WS_VISIBLE);
  Require(window->CreateIndirect(reinterpret_cast<LPCDLGTEMPLATE>(bytes.data())), "hidden main creation");
}

class UpdatePrompt : public CEUpdaterDlg {
 public:

  bool reject_ = false;
  int explanations_ = 0;

  ~UpdatePrompt() override {
    if (::IsWindow(GetSafeHwnd()))
      DestroyWindow();
  }

  void Apply() {
    OnOK();
  }

  INT_PTR Result() const {
    return m_nModalResult;
  }

  void Cancel() {
    OnCancel();
  }

 protected:

  void DoDataExchange(CDataExchange* data) override {
    CEUpdaterDlg::DoDataExchange(data);
    if (reject_ && data->m_bSaveAndValidate)
      AfxThrowUserException();
  }

  void ExplainDownload() override {
    ++explanations_;
  }
};

void TestUpdateAndAbout(const std::wstring& root) {
  Scenario();
  Require(AfxInitRichEditEx(), "RichEdit startup");
  Core()->GetSystemSet()->update_save_path_ = L"C:\\fixture";
  Core()->GetInterfaceSet()->check_for_updates_ = TRUE;
  UpdatePrompt prompt;
  Open(&prompt);
  prompt.SetDlgItemText(IDC_3F_PATH, L"rejected path");
  prompt.CheckDlgButton(IDC_3F_CHECK_FOR_UPDATES, BST_UNCHECKED);
  prompt.reject_ = true;
  prompt.Apply();
  Require(prompt.explanations_ == 0 && prompt.Result() != IDOK && prompt.path_ == L"rejected path" &&
              Core()->GetSystemSet()->update_save_path_ == L"C:\\fixture" && Core()->GetInterfaceSet()->check_for_updates_,
          "invalid updater settings published or showed notice");
  prompt.reject_ = false;
  prompt.SetDlgItemText(IDC_3F_PATH, root.c_str());
  prompt.Apply();
  Require(prompt.explanations_ == 1 && Core()->GetSystemSet()->update_save_path_ == root.c_str(), "update prompt accepted path");
  Scenario();
  Core()->GetInterfaceSet()->check_for_updates_ = TRUE;
  {
    UpdatePrompt invalid_cancel;
    Open(&invalid_cancel);
    invalid_cancel.SetDlgItemText(IDC_3F_PATH, L"invalid draft");
    invalid_cancel.CheckDlgButton(IDC_3F_CHECK_FOR_UPDATES, BST_UNCHECKED);
    invalid_cancel.reject_ = true;
    invalid_cancel.Cancel();
    Require(invalid_cancel.Result() == IDCANCEL && Core()->GetSystemSet()->update_save_path_ == root.c_str() &&
                Core()->GetInterfaceSet()->check_for_updates_,
            "invalid updater draft trapped cancel or changed settings");
  }
  UpdatePrompt cancel;
  Open(&cancel);
  cancel.CheckDlgButton(IDC_3F_CHECK_FOR_UPDATES, BST_UNCHECKED);
  cancel.Cancel();
  Require(!Core()->GetInterfaceSet()->check_for_updates_, "updater opt-out preference not retained on cancel");
  Scenario();
  CAboutDlg about;
  Open(&about);
  CString web, version;
  about.GetDlgItemText(IDC_04_STATIC_WEB, web);
  about.GetDlgItemText(IDC_04_STATIC_VERSION, version);
  Require(web == BACKUPTIME_CORP_PAGE && version == BACKUPTIME, "about links/version binding");
  about.DestroyWindow();

  Scenario();
  CEHTTPReader reader;
  const auto path = root + L"\\download-\u0416.bin";
  std::string contents;
  for (size_t index = 0; index < 20000; ++index)
    contents.push_back(static_cast<char>((index * 17 + index / 251) % 256));
  size_t offset = 0;
  Require(reader.SaveResponseToDisk(
              [&](LPBYTE buffer, DWORD size, LPDWORD read) {
                *read = static_cast<DWORD>((std::min)(contents.size() - offset, static_cast<size_t>((std::min)(size, DWORD(37)))));
                memcpy(buffer, contents.data() + offset, *read);
                offset += *read;
                return TRUE;
              },
              path.c_str()) == contents.size(),
          "download byte count/EOF");
  std::ifstream input(path.c_str(), std::ios::binary);
  Require(std::string(std::istreambuf_iterator<char>(input), std::istreambuf_iterator<char>()) == contents, "download output bytes");
  input.close();
  Scenario();
  Require(reader.SaveResponseToDisk(
              [](LPBYTE, DWORD size, LPDWORD read) {
                *read = size + 1;
                return TRUE;
              },
              path.c_str()) == 0,
          "invalid download count accepted");
  Require(reader.SaveResponseToDisk(
              [](LPBYTE, DWORD, LPDWORD) {
                return FALSE;
              },
              path.c_str()) == 0,
          "failed download read accepted");
  Scenario();
  int calls = 0;
  test_support::Write(path, "retain on cancel");
  reader.SetCancellation([] {
    return true;
  });
  Require(reader.SaveResponseToDisk(
              [&](LPBYTE, DWORD, LPDWORD) {
                ++calls;
                return TRUE;
              },
              path.c_str()) == 0 &&
              calls == 0,
          "pre-cancelled download read content");
  std::ifstream retained(path.c_str(), std::ios::binary);
  Require(std::string(std::istreambuf_iterator<char>(retained), std::istreambuf_iterator<char>()) == "retain on cancel",
          "pre-cancelled download truncated existing output");
}

void TestDownloadFailures(const std::wstring& root) {
  const auto path = root + L"\\partial-download.bin";
  for (int fault = 0; fault < 3; ++fault) {
    Scenario();
    CEHTTPReader reader;
    bool cancelled = false;
    int calls = 0;
    reader.SetCancellation([&] {
      return cancelled;
    });
    const DWORD result = reader.SaveResponseToDisk(
        [&](LPBYTE buffer, DWORD capacity, LPDWORD read) -> BOOL {
          ++calls;
          if (calls == 1) {
            Require(capacity >= 3, "download buffer too small for fixture");
            memcpy(buffer, "abc", 3);
            *read = 3;
            cancelled = fault == 2;
            return TRUE;
          }
          *read = capacity + 1;
          return fault == 1;
        },
        path.c_str());
    Require(result == 0 && calls == (fault == 2 ? 1 : 2) && test_support::Read(path) == "abc",
            "partial read failure/oversized count/cancellation reported success, kept reading or wrote an invalid chunk");
    // Partial updater downloads may remain; the helper must close its handle.
    test_support::Write(path, "handle released");
  }

  Scenario();
  CEHTTPReader reader;
  test_support::Write(path, "retain on invalid reader");
  Require(
      reader.SaveResponseToDisk(CEHTTPReader::ChunkReader{}, path.c_str()) == 0 && test_support::Read(path) == "retain on invalid reader",
      "empty reader truncated output");

  Scenario();
  int calls = 0;
  {
    file_ops::FileHandle lock(CreateFile(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr));
    Require(lock.get() != INVALID_HANDLE_VALUE, "download output lock fixture");
    Require(reader.SaveResponseToDisk(
                [&](LPBYTE, DWORD, LPDWORD read) -> BOOL {
                  ++calls;
                  *read = 0;
                  return TRUE;
                },
                path.c_str()) == 0 &&
                calls == 0 && test_support::Read(path) == "retain on invalid reader",
            "failed output open consumed input/truncated file");
  }
  Scenario();
  Require(reader.SaveResponseToDisk(
              [](LPBYTE, DWORD, LPDWORD read) -> BOOL {
                *read = 0;
                return TRUE;
              },
              path.c_str()) == 0 &&
              test_support::Read(path).empty(),
          "empty response EOF did not close an empty file");
}

void TestMainWindow() {
  struct ModelRestore {
    SchedulesContainer schedules = *Core()->GetSchedules();
    ActionsContainer actions = *Core()->GetActions();

    ~ModelRestore() {
      *Core()->GetSchedules() = schedules;
      *Core()->GetActions() = actions;
    }
  } restore;

  Core()->GetSchedules()->DeleteAll();
  Core()->GetActions()->DeleteAll();
  auto schedule = std::make_unique<UISchedule>();
  auto* timer_schedule = schedule.get();
  schedule->SetAlias(L"manual/timed fixture");
  auto timer = std::make_unique<EventTime>();
  timer->SetActivationTime(FixedTime());
  auto* timer_ptr = timer.get();
  schedule->GetEvents()->AddEntry(timer.release());
  Core()->GetSchedules()->AddEntry(schedule.release());
  Core()->GetActions()->AddEntry(new ActionPause);
  MainWindow window;
  Open(&window);
  Scenario();
  Require(window.Current() == &window.schedules_list_ && window.GetDlgItem(IDC_03_BUTTON_NEW)->IsWindowEnabled(), "schedule tab selection");
  window.Tab(1);
  Require(window.Current() == &window.actions_list_ && !window.GetDlgItem(IDC_03_BUTTON_NEW)->IsWindowEnabled(), "action tab selection");
  window.Tab(2);
  Require(window.Current() == &window.messages_list_ && !window.GetDlgItem(IDC_03_BUTTON_NEW)->IsWindowEnabled(), "message tab selection");
  Scenario();
  window.Tab(0);
  window.schedules_list_.SetItemState(0, LVIS_SELECTED, LVIS_SELECTED);
  window.Selection();
  Require(window.GetDlgItem(IDC_03_BUTTON_RUNNOW)->IsWindowEnabled(), "selected active schedule cannot run");
  window.Run();
  Require(timer_schedule->calls_ == 1 && window.saves_ == 1, "run-now command did not submit/save");
  timer_schedule->SetActive(FALSE);
  window.Selection();
  Require(!window.GetDlgItem(IDC_03_BUTTON_RUNNOW)->IsWindowEnabled(), "inactive schedule run button enabled");
  Scenario();
  timer_schedule->SetActive(TRUE);
  timer_schedule->accept_ = false;
  window.reenter_ = true;
  window.Tick();
  Require(window.polls_ == 1 && window.TimerAllowed() && timer_ptr->GetLastActivationTime().IsEmpty(),
          "timer reentrancy/admission rollback");
  timer_schedule->accept_ = true;
  window.Tick();
  Require(window.polls_ == 2 && timer_ptr->GetLastActivationTime() == FixedTime(), "fixed timer retry not dispatched");
  Scenario();
  timer_ptr->SetLastActivationTime(CompactTime(0));
  timer_schedule->fail_ = true;
  bool threw = false;
  try {
    window.Tick();
  } catch (const std::runtime_error&) {
    threw = true;
  }
  Require(threw && window.TimerAllowed() && timer_ptr->GetLastActivationTime().IsEmpty(), "timer exception disabled future checks");
  timer_schedule->fail_ = false;
  window.Tick();
  Require(timer_ptr->GetLastActivationTime() == FixedTime(), "timer could not retry after exception");
  CString status;
  window.GetDlgItemText(IDC_03_STATIC_STATUS, status);
  Require(status == L" Monitored Schedules: 1 , Active Schedules: 0", "timer status did not report schedule/job counts");
  Scenario();
  auto device_schedule = std::make_unique<UISchedule>();
  device_schedule->SetDeleteAfterEvent(TRUE);
  auto device = std::make_unique<EventDevice>();
  device->SetStateFilter(DeviceState::CONNECTED, TRUE);
  device->SetDeviceName(L"fixture*");
  device_schedule->GetEvents()->AddEntry(device.release());
  Core()->GetSchedules()->AddAndList(device_schedule.release(), &window.schedules_list_);
  DEV_BROADCAST_VOLUME volume = {};
  volume.dbcv_size = sizeof(volume);
  volume.dbcv_devicetype = DBT_DEVTYP_VOLUME;
  volume.dbcv_unitmask = DWORD(1) << 4;
  const auto* header = reinterpret_cast<const DEV_BROADCAST_HDR*>(&volume);
  const int saves = window.saves_;
  window.Device(DBT_DEVICEARRIVAL, header);
  Require(Core()->GetSchedules()->GetEntriesCount() == 1 && window.schedules_list_.GetItemCount() == 1 && window.saves_ == saves + 1,
          "device dispatch did not detach/delete/save one-shot schedule");
  window.Device(DBT_DEVICEARRIVAL, nullptr);
  Require(window.saves_ == saves + 1, "invalid device notification dispatched");
  Scenario();
  auto active = std::make_unique<UISchedule>();
  auto inactive = std::make_unique<UISchedule>();
  auto* active_ptr = active.get();
  auto* inactive_ptr = inactive.get();
  inactive->SetActive(FALSE);
  Core()->GetSchedules()->AddAndList(active.release(), &window.schedules_list_);
  Core()->GetSchedules()->AddAndList(inactive.release(), &window.schedules_list_);
  window.RunAll();
  Require(active_ptr->calls_ == 1 && inactive_ptr->calls_ == 0, "run-all did not respect inactive schedules");
  Scenario();
  Core()->GetInterfaceSet()->system_tray_icon_ = TRUE;
  Core()->GetRunTimeSet()->system_tray_wnd_ = nullptr;
  window.jobs_ = 1;
  window.Tick();
  Require(window.tray_adds_ == 1 && window.tray_modifies_ == 1, "tray restart/working state not published");
  window.jobs_ = 0;
  window.Tick();
  Require(window.tray_modifies_ == 2, "idle tray state not published");
  window.Tick();
  Require(window.tray_adds_ == 1 && window.tray_modifies_ == 2, "unchanged tray state was republished");
  Scenario();
  MSG message = {};
  message.message = WM_KEYDOWN;
  message.wParam = VK_ESCAPE;
  Require(window.PreTranslateMessage(&message) && window.minimized_ == 1, "escape minimize routing");
  message.message = MSG_SHOWWINDOW;
  Require(window.PreTranslateMessage(&message) && window.shown_ == 1, "show-window routing");
  window.Help();
  Require(window.help_ == L"ms-its:backuptime.chm::/html/main-window.html", "help route");
  Scenario();
  window.jobs_ = 1;
  const int before_exit = window.saves_;
  Require(!window.Exit() && window.questions_ == 1 && window.TimerAllowed() && window.stops_ == 0 && window.saves_ == before_exit,
          "busy exit rejection stopped service/timer or saved");
  window.confirm_ = TRUE;
  Require(window.Exit() && !window.TimerAllowed() && window.stops_ == 1 && window.saves_ == before_exit + 1,
          "accepted shutdown did not stop updater/save");
  Require(window.tray_deletes_ == 1, "shutdown did not remove tray icon");
}
}  // namespace

void RunApplicationTests() {
  struct Restore {
    CESettingsSystem system = *Core()->GetSystemSet();
    CESettingsInterface ui = *Core()->GetInterfaceSet();
    BOOL silent = Core()->GetRunTimeSet()->shutdown_in_progress_;
    HWND tray = Core()->GetRunTimeSet()->system_tray_wnd_;

    ~Restore() {
      *Core()->GetSystemSet() = system;
      *Core()->GetInterfaceSet() = ui;
      Core()->GetRunTimeSet()->shutdown_in_progress_ = silent;
      Core()->GetRunTimeSet()->system_tray_wnd_ = tray;
    }
  } restore;

  Core()->GetSystemSet()->beep_on_errors_ = FALSE;
  Core()->GetInterfaceSet()->check_for_updates_ = FALSE;
  Core()->GetInterfaceSet()->system_tray_icon_ = FALSE;
  Core()->GetInterfaceSet()->run_minimized_ = FALSE;
  Core()->GetRunTimeSet()->shutdown_in_progress_ = FALSE;
  const auto root = test_support::UniqueDirectory(L"application");
  scenarios = 0;
  TestStartup(root);
  TestMainWindow();
  TestUpdateAndAbout(root);
  TestDownloadFailures(root);
  std::cout << "application: " << scenarios << " startup/runtime/main-window scenarios passed; host effects isolated\n";
}
