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

class Profile {
 public:

  explicit Profile(const std::wstring& path) : old_(AfxGetApp()->m_pszProfileName) {
    Require(!AfxGetApp()->m_pszRegistryKey, "profile would access registry");
    std::ofstream file(path.c_str(), std::ios::binary);
    file.write("\xff\xfe", 2);
    Require(file.good(), "profile creation");
    file.close();
    AfxGetApp()->m_pszProfileName = _wcsdup(path.c_str());
  }

  ~Profile() {
    free(const_cast<wchar_t*>(AfxGetApp()->m_pszProfileName));
    AfxGetApp()->m_pszProfileName = old_;
  }

 private:

  LPCWSTR old_;
};

class Runtime : public CESettingsRunTime {
 public:

  std::wstring root;
  bool fail = false;
  int privilege_calls = 0;

 protected:

  HRESULT ReadKnownFolder(int folder, CString* path) override {
    if (fail)
      return E_FAIL;
    *path = (root + ((folder & 0xFF) == CSIDL_APPDATA ? L"\\AppData" : L"\\Documents")).c_str();
    return S_OK;
  }

  BOOL EnableShutdownPrivilege() override {
    ++privilege_calls;
    return FALSE;
  }
};

class Startup : public CoreObject {
 public:

  std::wstring root;
  bool runtime_ok = true;
  BOOL power = FALSE;
  BOOL profile_ok = TRUE;
  int runtime_calls = 0;
  int profile_calls = 0;
  std::vector<std::wstring> errors;

 protected:

  BOOL LoadRuntimeSettings() override {
    ++runtime_calls;
    GetRunTimeSet()->m_csUserDataFolder = root.c_str();
    GetRunTimeSet()->m_boolPrivelegiesForShutdown = power;
    return runtime_ok;
  }

  BOOL SaveProfileSettings() override {
    ++profile_calls;
    return profile_ok;
  }

  void StartupError(LPCWSTR message) override {
    errors.emplace_back(message);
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
  runtime.root = root;
  Require(runtime.LoadSettings() && runtime.privilege_calls == 1 && !runtime.m_boolPrivelegiesForShutdown &&
              runtime.m_csUserDataFolder == (root + L"\\AppData\\CEZEO software\\BackUpTime\\").c_str() &&
              runtime.m_csMyDocumentsPath == (root + L"\\Documents").c_str() &&
              runtime.m_csExePath == runtime.m_csAppPath + L"BackUp.exe" && CEFile::IsExist(runtime.m_csUserDataFolder),
          "runtime known folders/executable/privilege boundary");
  Scenario();
  Runtime missing;
  missing.root = root;
  missing.fail = true;
  Require(!missing.LoadSettings() && missing.m_csUserDataFolder.IsEmpty(), "missing known-folder provider did not fail safely");
  for (BOOL power : {FALSE, TRUE}) {
    Scenario();
    Startup startup;
    startup.root = Directory(root + (power ? L"\\with-power" : L"\\without-power"));
    startup.power = power;
    Require(startup.Start() && startup.errors.empty() && startup.runtime_calls == 1 &&
                startup.GetActions()->GetEntriesCount() == (power ? 9 : 8) && startup.GetEvents()->GetEntriesCount() == 2,
            "startup catalogs/privilege policy");
    Require(startup.GetActions()->GetEntry(0)->GetType() == TYPE_ACTION_COPY &&
                startup.GetActions()->GetEntry(1)->GetType() == TYPE_ACTION_SYNC &&
                startup.GetEvents()->GetEntry(0)->GetType() == TYPE_EVENT_TIME &&
                startup.GetEvents()->GetEntry(1)->GetType() == TYPE_EVENT_DEVICE,
            "startup catalog ordering");
  }
  Scenario();
  Startup failed;
  failed.root = root;
  failed.runtime_ok = false;
  Require(!failed.Start() && failed.GetActions()->GetEntriesCount() == 0, "runtime failure continued startup");
  Scenario();
  Require(AfxGetApp()->WriteProfileString(L"Interface Settings", L"m_csLanguage", L"missing-language"), "language fallback fixture");
  Startup fallback;
  fallback.root = Directory(root + L"\\fallback");
  Require(fallback.Start() && fallback.errors.empty(), "missing preferred language did not fall back");
  Scenario();
  Startup corrupt;
  corrupt.root = Directory(root + L"\\corrupt");
  std::ofstream((corrupt.root + L"\\schedules.json").c_str(), std::ios::binary) << "{";
  Require(!corrupt.Start() && corrupt.errors.size() == 1 && !corrupt.SaveSettings(), "corrupt startup data loaded or overwritten");
  Scenario();
  Startup save;
  save.root = Directory(root + L"\\save");
  save.GetRunTimeSet()->m_csUserDataFolder = save.root.c_str();
  save.profile_ok = FALSE;
  Require(!save.SaveSettings() && save.profile_calls == 1 && CEFile::IsExist((save.root + L"\\schedules.json").c_str()) &&
              CEFile::IsExist((save.root + L"\\messages.json").c_str()),
          "profile failure skipped independent JSON saves or reported success");
  save.profile_ok = TRUE;
  Require(save.SaveSettings(), "settings save recovery");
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
  no_language.root = root;
  Require(!no_language.Start() && no_language.errors.size() == 1, "missing languages did not report startup failure");
}

CompactTime FixedTime() {
  CompactTime time(0);
  Require(time.SetFromMinutes(36543675), "fixed tick");
  return time;
}

class UISchedule : public Schedule {
 public:

  int calls = 0;
  bool accept = true;
  bool fail = false;

 protected:

  BOOL SubmitJob() override {
    ++calls;
    if (fail)
      throw std::runtime_error("injected UI admission exception");
    return accept;
  }
};

class MainWindow : public CBackUpDlg {
 public:

  int saves = 0, polls = 0, stops = 0, minimized = 0, shown = 0, questions = 0;
  int jobs = 0;
  BOOL confirm = FALSE;
  bool reenter = false;
  std::wstring help;
  int tray_adds = 0, tray_modifies = 0, tray_deletes = 0;
  HWND shell = reinterpret_cast<HWND>(1);

  ~MainWindow() override {
    if (::IsWindow(GetSafeHwnd())) {
      m_mfcListCtrlSchedules.DeleteAllItems();
      m_mfcListCtrlActions.DeleteAllItems();
      m_mfcListCtrlLog.DeleteAllItems();
      DestroyWindow();
    }
  }

  void Tab(int index) {
    m_mfcTabCtrl.SetCurSel(index);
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
    return m_boolAllowTimer != FALSE;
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
      m_mfcTabCtrl.InsertItem(index, L"fixture tab");
    Core()->GetSchedules()->AddListCtrlColumns(&m_mfcListCtrlSchedules, FALSE);
    Core()->GetSchedules()->AddItemsToListCtrl(&m_mfcListCtrlSchedules);
    Core()->GetActions()->AddListCtrlColumns(&m_mfcListCtrlActions, FALSE);
    Core()->GetActions()->AddItemsToListCtrl(&m_mfcListCtrlActions);
    Core()->GetMessages()->AddListCtrlColumns(&m_mfcListCtrlLog, FALSE);
    device_events_ = DeviceEventDispatcher([](const std::wstring&, std::wstring* name) {
      *name = L"fixture volume";
      return true;
    });
    m_intTimer = 0;
    m_boolTrayIconType = FALSE;
    Tab(0);
    return TRUE;
  }

  BOOL SaveApplicationSettings() override {
    ++saves;
    return TRUE;
  }

  EVENT_DATA ReadTimerEvent() override {
    EVENT_DATA data;
    data.type = TYPE_EVENT_TIME;
    data.time = FixedTime();
    return data;
  }

  void PollUpdater() override {
    ++polls;
    if (reenter) {
      reenter = false;
      Tick();
    }
  }

  void StopUpdater() override {
    ++stops;
  }

  int JobCount() override {
    return jobs;
  }

  BOOL ConfirmBusyExit() override {
    ++questions;
    return confirm;
  }

  void MinimizeAppWindow() override {
    ++minimized;
  }

  void ShowAppWindow() override {
    ++shown;
  }

  void OpenHelpPage(LPCWSTR path) override {
    help = path;
  }

  HWND ShellTrayWindow() override {
    return shell;
  }

  void UpdateTray(DWORD command, HICON, LPCWSTR) override {
    if (command == NIM_ADD)
      ++tray_adds;
    if (command == NIM_MODIFY)
      ++tray_modifies;
    if (command == NIM_DELETE)
      ++tray_deletes;
  }
};

template <class Dialog>
void Open(Dialog* window) {
  const auto resource = FindResource(AfxGetResourceHandle(), MAKEINTRESOURCE(Dialog::IDD), RT_DIALOG);
  Require(resource != nullptr, "main dialog resource");
  const auto size = SizeofResource(AfxGetResourceHandle(), resource);
  const auto* data = static_cast<const BYTE*>(LockResource(LoadResource(AfxGetResourceHandle(), resource)));
  std::vector<BYTE> bytes(data, data + size);
  const size_t offset = *reinterpret_cast<const WORD*>(data + 2) == 0xFFFF ? 12 : 0;
  *reinterpret_cast<DWORD*>(bytes.data() + offset) &= ~DWORD(WS_VISIBLE);
  Require(window->CreateIndirect(reinterpret_cast<LPCDLGTEMPLATE>(bytes.data())), "hidden main creation");
}

class UpdatePrompt : public CEUpdaterDlg {
 public:

  bool reject = false;
  int explanations = 0;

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
    if (reject && data->m_bSaveAndValidate)
      AfxThrowUserException();
    CEUpdaterDlg::DoDataExchange(data);
  }

  void ExplainDownload() override {
    ++explanations;
  }
};

void TestUpdateAndAbout(const std::wstring& root) {
  Scenario();
  Require(AfxInitRichEditEx(), "RichEdit startup");
  Core()->GetSystemSet()->m_csUpdateSavePath = L"C:\\fixture";
  UpdatePrompt prompt;
  Open(&prompt);
  prompt.m_csPath = L"rejected path";
  prompt.reject = true;
  prompt.Apply();
  Require(prompt.explanations == 0 && Core()->GetSystemSet()->m_csUpdateSavePath == L"C:\\fixture",
          "invalid updater settings published or showed notice");
  prompt.reject = false;
  prompt.SetDlgItemText(IDC_3F_PATH, root.c_str());
  prompt.Apply();
  Require(prompt.explanations == 1 && Core()->GetSystemSet()->m_csUpdateSavePath == root.c_str(), "update prompt accepted path");
  Scenario();
  Core()->GetInterfaceSet()->checkForUpdates = TRUE;
  {
    UpdatePrompt invalid_cancel;
    Open(&invalid_cancel);
    invalid_cancel.m_csPath = L"invalid draft";
    invalid_cancel.reject = true;
    invalid_cancel.Cancel();
    Require(invalid_cancel.Result() == IDCANCEL && Core()->GetSystemSet()->m_csUpdateSavePath == root.c_str(),
            "invalid updater draft trapped cancel or changed settings");
  }
  UpdatePrompt cancel;
  Open(&cancel);
  cancel.CheckDlgButton(IDC_3F_CHECK_FOR_UPDATES, BST_UNCHECKED);
  cancel.Cancel();
  Require(!Core()->GetInterfaceSet()->checkForUpdates, "updater opt-out preference not retained on cancel");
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
  const std::string contents(20000, 'x');
  size_t offset = 0;
  Require(reader.SaveResponseToDisk(
              [&](LPBYTE buffer, DWORD size, LPDWORD read) {
                *read = static_cast<DWORD>((std::min)(contents.size() - offset, static_cast<size_t>(size)));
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
  std::ofstream(path.c_str(), std::ios::binary | std::ios::trunc) << "retain on cancel";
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
  Require(window.Current() == &window.m_mfcListCtrlSchedules && window.GetDlgItem(IDC_03_BUTTON_NEW)->IsWindowEnabled(),
          "schedule tab selection");
  window.Tab(1);
  Require(window.Current() == &window.m_mfcListCtrlActions && !window.GetDlgItem(IDC_03_BUTTON_NEW)->IsWindowEnabled(),
          "action tab selection");
  window.Tab(2);
  Require(window.Current() == &window.m_mfcListCtrlLog && !window.GetDlgItem(IDC_03_BUTTON_NEW)->IsWindowEnabled(),
          "message tab selection");
  Scenario();
  window.Tab(0);
  window.m_mfcListCtrlSchedules.SetItemState(0, LVIS_SELECTED, LVIS_SELECTED);
  window.Selection();
  Require(window.GetDlgItem(IDC_03_BUTTON_RUNNOW)->IsWindowEnabled(), "selected active schedule cannot run");
  window.Run();
  Require(timer_schedule->calls == 1 && window.saves == 1, "run-now command did not submit/save");
  timer_schedule->SetActive(FALSE);
  window.Selection();
  Require(!window.GetDlgItem(IDC_03_BUTTON_RUNNOW)->IsWindowEnabled(), "inactive schedule run button enabled");
  Scenario();
  timer_schedule->SetActive(TRUE);
  timer_schedule->accept = false;
  window.reenter = true;
  window.Tick();
  Require(window.polls == 1 && window.TimerAllowed() && timer_ptr->GetLastActivationTime().IsEmpty(),
          "timer reentrancy/admission rollback");
  timer_schedule->accept = true;
  window.Tick();
  Require(window.polls == 2 && timer_ptr->GetLastActivationTime() == FixedTime(), "fixed timer retry not dispatched");
  Scenario();
  timer_ptr->SetLastActivationTime(CompactTime(0));
  timer_schedule->fail = true;
  bool threw = false;
  try {
    window.Tick();
  } catch (const std::runtime_error&) {
    threw = true;
  }
  Require(threw && window.TimerAllowed() && timer_ptr->GetLastActivationTime().IsEmpty(), "timer exception disabled future checks");
  timer_schedule->fail = false;
  window.Tick();
  Require(timer_ptr->GetLastActivationTime() == FixedTime(), "timer could not retry after exception");
  CString status;
  window.GetDlgItemText(IDC_03_STATIC_STATUS, status);
  Require(!status.IsEmpty(), "timer did not refresh status");
  Scenario();
  auto device_schedule = std::make_unique<UISchedule>();
  device_schedule->SetDeleteAfterEvent(TRUE);
  auto device = std::make_unique<EventDevice>();
  device->SetStateFilter(DEVICE_STATE::CONNECTED, TRUE);
  device->SetDeviceName(L"fixture*");
  device_schedule->GetEvents()->AddEntry(device.release());
  Core()->GetSchedules()->AddAndList(device_schedule.release(), &window.m_mfcListCtrlSchedules);
  DEV_BROADCAST_VOLUME volume = {};
  volume.dbcv_size = sizeof(volume);
  volume.dbcv_devicetype = DBT_DEVTYP_VOLUME;
  volume.dbcv_unitmask = DWORD(1) << 4;
  const auto* header = reinterpret_cast<const DEV_BROADCAST_HDR*>(&volume);
  const int saves = window.saves;
  window.Device(DBT_DEVICEARRIVAL, header);
  Require(Core()->GetSchedules()->GetEntriesCount() == 1 && window.m_mfcListCtrlSchedules.GetItemCount() == 1 && window.saves == saves + 1,
          "device dispatch did not detach/delete/save one-shot schedule");
  window.Device(DBT_DEVICEARRIVAL, nullptr);
  Require(window.saves == saves + 1, "invalid device notification dispatched");
  Scenario();
  auto active = std::make_unique<UISchedule>();
  auto inactive = std::make_unique<UISchedule>();
  auto* active_ptr = active.get();
  auto* inactive_ptr = inactive.get();
  inactive->SetActive(FALSE);
  Core()->GetSchedules()->AddAndList(active.release(), &window.m_mfcListCtrlSchedules);
  Core()->GetSchedules()->AddAndList(inactive.release(), &window.m_mfcListCtrlSchedules);
  window.RunAll();
  Require(active_ptr->calls == 1 && inactive_ptr->calls == 0, "run-all did not respect inactive schedules");
  Scenario();
  Core()->GetInterfaceSet()->systemTrayIcon = TRUE;
  Core()->GetRunTimeSet()->m_hSystemTrayWnd = nullptr;
  window.jobs = 1;
  window.Tick();
  Require(window.tray_adds == 1 && window.tray_modifies == 1, "tray restart/working state not published");
  window.jobs = 0;
  window.Tick();
  Require(window.tray_modifies == 2, "idle tray state not published");
  window.Tick();
  Require(window.tray_adds == 1 && window.tray_modifies == 2, "unchanged tray state was republished");
  Scenario();
  MSG message = {};
  message.message = WM_KEYDOWN;
  message.wParam = VK_ESCAPE;
  Require(window.PreTranslateMessage(&message) && window.minimized == 1, "escape minimize routing");
  message.message = MSG_SHOWWINDOW;
  Require(window.PreTranslateMessage(&message) && window.shown == 1, "show-window routing");
  window.Help();
  Require(window.help == L"ms-its:backuptime.chm::/html/main-window.html", "help route");
  Scenario();
  window.jobs = 1;
  const int before_exit = window.saves;
  Require(!window.Exit() && window.questions == 1 && window.TimerAllowed() && window.stops == 0 && window.saves == before_exit,
          "busy exit rejection stopped service/timer or saved");
  window.confirm = TRUE;
  Require(window.Exit() && !window.TimerAllowed() && window.stops == 1 && window.saves == before_exit + 1,
          "accepted shutdown did not stop updater/save");
  Require(window.tray_deletes == 1, "shutdown did not remove tray icon");
}
}  // namespace

void RunApplicationTests() {
  struct Restore {
    CESettingsSystem system = *Core()->GetSystemSet();
    CESettingsInterface ui = *Core()->GetInterfaceSet();
    BOOL silent = Core()->GetRunTimeSet()->m_boolSilentForShutdown;
    HWND tray = Core()->GetRunTimeSet()->m_hSystemTrayWnd;

    ~Restore() {
      *Core()->GetSystemSet() = system;
      *Core()->GetInterfaceSet() = ui;
      Core()->GetRunTimeSet()->m_boolSilentForShutdown = silent;
      Core()->GetRunTimeSet()->m_hSystemTrayWnd = tray;
    }
  } restore;

  Core()->GetSystemSet()->beepOnErrors = FALSE;
  Core()->GetInterfaceSet()->checkForUpdates = FALSE;
  Core()->GetInterfaceSet()->systemTrayIcon = FALSE;
  Core()->GetInterfaceSet()->runMinimized = FALSE;
  Core()->GetRunTimeSet()->m_boolSilentForShutdown = FALSE;
  wchar_t full[MAX_PATH] = {};
  const std::wstring relative =
      L"..\\..\\tests\\application-" + std::to_wstring(GetCurrentProcessId()) + L"-" + std::to_wstring(GetTickCount64());
  Require(GetFullPathName(relative.c_str(), MAX_PATH, full, nullptr) > 0, "fixture path");
  scenarios = 0;
  TestStartup(Directory(full));
  TestMainWindow();
  TestUpdateAndAbout(full);
  std::cout << "application: " << scenarios << " startup/runtime/main-window scenarios passed; host effects isolated\n";
}
