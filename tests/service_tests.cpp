#include "stdafx.h"

#include "service_tests.h"

#include <fstream>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "CEFile.h"
#include "CESettingsInterface.h"
#include "CESettingsSystem.h"
#include "CESettingsWindows.h"
#include "languages_container.h"
#include "messages_container.h"
#include "string_utils.h"
#include "system_utils.h"
#include "test_support.h"
#include "ui/native_reporting.h"

namespace {
size_t scenarios = 0;

void Require(bool value, const char* message) {
  if (!value)
    throw std::runtime_error(std::string("service test: ") + message);
}

void Scenario() {
  ++scenarios;
}

using test_support::Profile;

void TestFixtureIsolation(const std::wstring& root) {
  Scenario();
  const auto first = test_support::UniqueDirectory(L"isolation");
  const auto second = test_support::UniqueDirectory(L"isolation");
  Require(first != second && CEFile::IsExist(first.c_str()) && CEFile::IsExist(second.c_str()), "fixture directory uniqueness");
  bool failed = false;
  try {
    test_support::Write(root + L"\\missing-parent\\file", "must fail");
  } catch (const std::runtime_error&) {
    failed = true;
  }
  Require(failed, "failed fixture write was ignored");

  Scenario();
  const auto original = AfxGetApp()->m_pszProfileName;
  {
    Profile outer(root + L"\\outer.ini");
    Require(AfxGetApp()->WriteProfileInt(L"fixture", L"value", 42), "outer profile write");
    try {
      Profile inner(root + L"\\inner.ini");
      Require(AfxGetApp()->GetProfileInt(L"fixture", L"value", 7) == 7, "nested profile inherited values");
      throw 42;
    } catch (int) {}
    Require(AfxGetApp()->GetProfileInt(L"fixture", L"value", 0) == 42, "nested profile did not restore on unwind");
  }
  Require(AfxGetApp()->m_pszProfileName == original, "profile guard did not restore original pointer");

  Scenario();
  const auto name = L"BACKUPTIME_RESTORE_" + test_support::UniqueToken();
  {
    test_support::EnvironmentValue outer(name, L"original \u0416");
    try {
      test_support::EnvironmentValue inner(name, L"replacement");
      throw 42;
    } catch (int) {}
    wchar_t value[64] = {};
    Require(GetEnvironmentVariable(name.c_str(), value, _countof(value)) == 10 && std::wstring(value) == L"original \u0416",
            "environment guard did not restore previous value on unwind");
  }
  SetLastError(ERROR_SUCCESS);
  Require(GetEnvironmentVariable(name.c_str(), nullptr, 0) == 0 && GetLastError() == ERROR_ENVVAR_NOT_FOUND,
          "environment guard retained newly created variable");
}

class InterfaceSettings : public CESettingsInterface {
 public:

  int calls_ = 0;
  BOOL requested_ = FALSE;
  BOOL succeed_ = TRUE;

 protected:

  BOOL SetStartupRegistration(BOOL enabled) override {
    ++calls_;
    requested_ = enabled;
    return succeed_;
  }
};

void TestSettings(const std::wstring& root) {
  Profile profile(root + L"\\settings.ini");
  Scenario();
  CESettingsSystem system;
  Require(system.LoadSettings() && !system.check_folders_size_ && system.entries_in_log_ == 2048 && system.beep_on_errors_ &&
              !system.beep_on_speaker_ && !system.include_copied_files_in_log_,
          "system defaults");
  system.check_folders_size_ = TRUE;
  system.entries_in_log_ = 7000;
  system.beep_on_errors_ = FALSE;
  system.beep_on_speaker_ = TRUE;
  system.include_copied_files_in_log_ = TRUE;
  system.update_save_path_ = L"C:\\update \u0416\\download.exe";
  system.checked_time_ = MAXDWORD;
  system.checked_build_ = 123456;
  Require(system.SaveSettings(), "system save");
  Scenario();
  CESettingsSystem restored;
  Require(restored.LoadSettings() && restored.check_folders_size_ && restored.entries_in_log_ == 7000 && !restored.beep_on_errors_ &&
              restored.beep_on_speaker_ && restored.include_copied_files_in_log_ &&
              restored.update_save_path_ == system.update_save_path_ && restored.checked_time_ == MAXDWORD &&
              restored.checked_build_ == 123456,
          "system persisted fields");
  Scenario();
  Require(AfxGetApp()->WriteProfileInt(L"System Settings", L"entriesInLog", 1048901), "log limit profile fixture");
  Require(restored.LoadSettings() && restored.entries_in_log_ == 1048900, "log limit upper bound");

  InterfaceSettings ui_settings;
  Scenario();
  Require(ui_settings.LoadSettings() && ui_settings.list_grid_ && ui_settings.run_minimized_ && ui_settings.start_at_boot_ &&
              ui_settings.system_tray_icon_ && !ui_settings.ask_before_exit_ && ui_settings.check_for_updates_,
          "interface defaults");
  ui_settings.language_ = L"Russian \u0416";
  ui_settings.list_grid_ = FALSE;
  ui_settings.run_minimized_ = FALSE;
  ui_settings.start_at_boot_ = FALSE;
  ui_settings.system_tray_icon_ = FALSE;
  ui_settings.ask_before_exit_ = TRUE;
  ui_settings.check_for_updates_ = FALSE;
  Require(ui_settings.SaveSettings() && ui_settings.calls_ == 1 && !ui_settings.requested_, "interface disable autorun decision");
  Scenario();
  InterfaceSettings loaded;
  Require(loaded.LoadSettings() && loaded.language_ == ui_settings.language_ && !loaded.list_grid_ && !loaded.run_minimized_ &&
              !loaded.start_at_boot_ && !loaded.system_tray_icon_ && loaded.ask_before_exit_ && !loaded.check_for_updates_,
          "interface persisted fields");
  Scenario();
  ui_settings.start_at_boot_ = TRUE;
  ui_settings.succeed_ = FALSE;
  Require(!ui_settings.SaveSettings() && ui_settings.calls_ == 2 && ui_settings.requested_, "autorun failure ignored");
  Require(loaded.LoadSettings() && loaded.start_at_boot_, "autorun failure skipped unrelated profile settings");

  using Member = WindowPlacement CESettingsWindows::*;
  const Member members[] = {&CESettingsWindows::main_window_,
                            &CESettingsWindows::add_entries_,
                            &CESettingsWindows::scheduler_editor_,
                            &CESettingsWindows::action_copy_editor_,
                            &CESettingsWindows::sync_editor_,
                            &CESettingsWindows::action7_zip_editor_,
                            &CESettingsWindows::action_delete_editor_,
                            &CESettingsWindows::folder_editor_,
                            &CESettingsWindows::message_editor_,
                            &CESettingsWindows::folder_dynamic_editor_,
                            &CESettingsWindows::folder_custom_editor_,
                            &CESettingsWindows::ftp_select_dlg_};
  CESettingsWindows windows;
  for (size_t index = 0; index < _countof(members); ++index) {
    auto& value = windows.*members[index];
    Require(value.valid == 0, "window default not empty");
    value.x = static_cast<int>(index) - 4;
    value.y = 100;
    value.width = 640;
    value.height = 480;
    value.valid = TRUE;
    value.is_maximized = static_cast<BYTE>(index % 2);
  }
  Require(windows.SaveSettings(), "window save");
  CESettingsWindows window_copy;
  Require(window_copy.LoadSettings(), "window load");
  for (const auto member : members) {
    Scenario();
    Require(memcmp(&(windows.*member), &(window_copy.*member), sizeof(WindowPlacement)) == 0, "window setting round trip");
  }
  for (const auto bytes : {UINT(1), static_cast<UINT>(sizeof(WindowPlacement) - 1), static_cast<UINT>(sizeof(WindowPlacement) + 1)}) {
    Scenario();
    BYTE buffer[sizeof(WindowPlacement) + 1] = {};
    buffer[0] = 99;
    Require(AfxGetApp()->WriteProfileBinary(L"Windows Settings", L"m_stMainWindow", buffer, bytes), "malformed window fixture");
    WindowPlacement original = {};
    original.x = 42;
    auto target = original;
    Require(!CEHelper::GetProfileBinary(L"Windows Settings", L"m_stMainWindow", reinterpret_cast<LPBYTE>(&target), sizeof(target)) &&
                memcmp(&target, &original, sizeof(target)) == 0,
            "malformed binary partially replaced window placement");
  }
}

void TestMessages() {
  const int icons[] = {ICON_INFO, ICON_QUESTION, ICON_WARNING, ICON_ERROR, ICON_DONE, ICON_FAILED, ICON_EVENT_DEVICE};
  for (int icon = 0; icon < 7; ++icon) {
    Scenario();
    Message message(L"message \u0416\r\n\u4f60\u597d");
    message.SetIcon(static_cast<MessageIconType>(icon));
    message.SetListItem(42);
    picojson::object object;
    Require(message.Save(object), "message save");
    object["message_time"] = picojson::value(int64_t(2147483648LL));
    Require(message.Load(object), "fixed message time");
    Message loaded;
    Require(loaded.Load(object), "message reload");
    picojson::object after;
    loaded.Save(after);
    Require(picojson::value(object).serialize() == picojson::value(after).serialize() && loaded.GetImage() == icons[icon],
            "message Unicode/time/icon JSON");
    Require(std::wstring(loaded.GetDescription()) == L"message \u0416\r\n\u4f60\u597d" && loaded.GetIcon() == icon,
            "message loaded fields differ from independent expectations");
    std::unique_ptr<Entry> clone(message.GetNewCopy());
    Require(clone->GetListItem() == -1 && clone->GetImage() == icons[icon] &&
                std::wstring(clone->GetDescription()) == L"message \u0416\r\n\u4f60\u597d",
            "message clone UI/icon/text");
    clone->SetDescription(L"changed");
    Require(std::wstring(message.GetDescription()) == L"message \u0416\r\n\u4f60\u597d", "message clone changed original");
    LVITEM item = {};
    item.mask = LVIF_TEXT | LVIF_IMAGE;
    item.iSubItem = 1;
    loaded.GetListDispInfo(&item);
    Require(item.iImage == icons[icon] && std::wstring(item.pszText) == loaded.GetDescription(), "message list mapping");
    object["message_icon"] = picojson::value(int64_t(7));
    Require(!loaded.Load(object), "invalid message icon loaded");
    picojson::object rejected;
    Require(loaded.Save(rejected) && picojson::value(rejected).serialize() == picojson::value(after).serialize(),
            "invalid message icon changed live fields");
  }
  Scenario();
  MessagesContainer messages;
  CWnd host;
  Require(host.CreateEx(0, AfxRegisterWndClass(0), L"hidden message tests", WS_OVERLAPPED, CRect(0, 0, 500, 300), nullptr, 0),
          "message host");
  CEListCtrl list;
  Require(list.Create(WS_CHILD | LVS_REPORT, CRect(0, 0, 400, 200), &host, IDC_TEST_MESSAGE_LIST), "message list");
  messages.AddListCtrlColumns(&list);
  messages.AddMessage(L"first");
  messages.AddMessage(L"second");
  Require(messages.IsUpdated(), "append not marked dirty");
  messages.AutoAdd(&list);
  Require(!messages.IsUpdated() && list.GetItemCount() == 2 && messages.GetEntry(1)->GetListItem() == 1, "auto append/update reset");
  messages.AutoAdd(&list);
  Require(list.GetItemCount() == 2, "auto append duplicated clean log");
  Scenario();
  Core()->GetSystemSet()->entries_in_log_ = 1;
  messages.CleanUp(&list);
  Require(messages.GetEntriesCount() == 1 && list.GetItemCount() == 1 &&
              std::wstring(messages.GetEntry(0)->GetDescription()) == L"second" && messages.GetEntry(0)->GetListItem() == 0,
          "trim failed to update surviving observer index");
  Scenario();
  Require(list.DeleteAllItems() && messages.GetEntry(0)->GetListItem() == -1, "cleared list retained model observer");
  messages.AddItemsToListCtrl(&list);
  Require(list.GetItemCount() == 1, "cleared log could not repopulate");
  list.DeleteAllItems();
  list.DestroyWindow();
  host.DestroyWindow();
}

void TestLanguagePresentation() {
  Scenario();
  LanguagesContainer languages;
  Require(languages.GetLanguagesList(), "language discovery");
  std::vector<CString> names;
  Require(languages.GetNames(&names) && names.size() >= 2 && languages.ActivateLanguage(L"english"), "language list/activation");
  CString english;
  Require(languages.GetString(LNG_GROUP_ENTRY_NAMES, TYPE_ACTION_COPY, &english) && !english.IsEmpty(), "English action caption");
  CString after_missing;
  Require(!languages.ActivateLanguage(L"nonexistent") && languages.GetString(LNG_GROUP_ENTRY_NAMES, TYPE_ACTION_COPY, &after_missing) &&
              after_missing == english,
          "missing language damaged active catalog");
  Require(languages.ActivateLanguage(L"Russian"), "Russian activation");
  CString russian;
  Require(languages.GetString(LNG_GROUP_ENTRY_NAMES, TYPE_ACTION_COPY, &russian) && russian != english,
          "language switch retained English caption");
  Require(languages.ActivateLanguage(L"English"), "restore local language");
  Scenario();
  CMenu menu;
  Require(menu.CreatePopupMenu() && languages.GetMenu(LNG_GROUP_FOLDER_MENU, &menu) && menu.GetMenuItemCount() == 9,
          "localized folder menu count");
  const wchar_t* captions[] = {L"Add Folder",
                               L"Add Custom Folder",
                               L"Add Dynamic Folder",
                               L"Add copy of Folder",
                               nullptr,
                               L"Edit Folder settings",
                               L"Edit Specific settings",
                               nullptr,
                               L"Delete Folder"};
  for (int index = 0; index < 9; ++index) {
    if (!captions[index]) {
      Require((menu.GetMenuState(index, MF_BYPOSITION) & MF_SEPARATOR) != 0, "localized menu separator position");
      continue;
    }
    CString caption;
    Require(menu.GetMenuString(index, caption, MF_BYPOSITION) > 0 && caption == captions[index] &&
                menu.GetMenuItemID(index) == static_cast<UINT>(index + 1),
            "localized menu caption/command ordering");
  }
  CWnd host;
  Require(host.CreateEx(0, AfxRegisterWndClass(0), L"hidden language tests", WS_OVERLAPPED, CRect(0, 0, 200, 200), nullptr, 0),
          "language host");
  CComboBox combo;
  Require(combo.Create(WS_CHILD | CBS_DROPDOWNLIST, CRect(0, 0, 150, 100), &host, IDC_TEST_LANGUAGE_COMBO), "language combo");
  std::vector<CString> values;
  Require(languages.GetArray(LNG_GROUP_FULL_BACKUP_UNITS, &values) && languages.GetCombobox(LNG_GROUP_FULL_BACKUP_UNITS, &combo) &&
              combo.GetCount() == static_cast<int>(values.size()),
          "localized combo order/count");
  const wchar_t* intervals[] = {L"Backups", L"Minutes", L"Hours", L"Days"};
  Require(combo.GetCount() == static_cast<int>(_countof(intervals)), "localized interval catalog size");
  for (int index = 0; index < combo.GetCount(); ++index) {
    CString text;
    combo.GetLBText(index, text);
    Require(text == intervals[index] && values[index] == intervals[index], "localized combo text/order");
  }
  Scenario();
  DWORD tips[] = {0xA000, 17, 0};
  TOOLINFO tooltip = {};
  Require(languages.GetToolTip(tips, 17, &tooltip) && tooltip.lpszText && *tooltip.lpszText, "localized tooltip allocation");
  const std::wstring tip(tooltip.lpszText);
  free(tooltip.lpszText);
  tooltip.lpszText = nullptr;
  Require(tip == L"Help Button", "localized tooltip content");
  Require(!languages.GetToolTip(tips, 18, &tooltip), "missing tooltip unexpectedly matched");
  combo.DestroyWindow();
  host.DestroyWindow();
}

void TestUtilities(const std::wstring& root) {
  Scenario();
  const std::wstring unicode = L"A \u0416 \u4f60\u597d \U0001F600";
  Require(StringUtils::FromUtf8(StringUtils::ToUtf8(unicode)) == unicode && StringUtils::ToUtf8(L"").empty() &&
              StringUtils::FromUtf8("").empty(),
          "UTF-8 round trip");
  Scenario();
  std::string digits = "a0 19-z8";
  StringUtils::RemoveNonDigits(digits);
  Require(digits == "0198", "digit filtering");
  std::wstring wide = L"\u04160-9x";
  StringUtils::RemoveNonDigits(wide);
  Require(wide == L"09", "wide digit filtering");
  Scenario();
  std::vector<std::wstring> parts;
  const std::wstring source = L";one;;two;";
  StringUtils::each_slice(source.begin(), source.end(), L';', parts);
  Require(parts == std::vector<std::wstring>({L"one", L"two"}), "slice empty-field policy");
  std::wstring trimmed = L"  text  ";
  StringUtils::trim(trimmed, L' ');
  Require(trimmed == L"text", "wide trim");
  Require(StringUtils::CompareNoCase(L"", L"") && StringUtils::CompareNoCase(L"aBc", L"AbC") && !StringUtils::CompareNoCase(L"ab", L"a"),
          "case comparison");
  Scenario();
  CString spaces = L"  text  ";
  CEHelper::DeleteForceSpaces(&spaces);
  CEHelper::DeleteBackwardSpaces(&spaces);
  Require(spaces == L"text", "helper whitespace trimming");
  Scenario();
  Require(SystemUtils::PathAppendFileName(L"C:\\root", L"file.txt") == L"C:\\root\\file.txt" &&
              SystemUtils::GetFileNameFromPath(L"C:\\root\\\u0416.txt") == L"\u0416.txt" &&
              SystemUtils::GetFolderFromPath(L"C:\\root\\file.txt") == L"C:\\root\\",
          "path helpers");
  Require(StringUtils::EscapeAsciiString("a b") == "a%20b" && StringUtils::EscapeWideString(L"a b") == L"a%20b", "URL escaping");
  Scenario();
  const auto path = root + L"\\wrapper.bin";
  CEFile file;
  Require(file.Open(path.c_str(), CEFile::eModeReadWrite | CEFile::eModeCreate), "file wrapper create");
  DWORD count = 0;
  char bytes[] = "abc";
  Require(file.Write(bytes, 3, &count) && count == 3 && file.GetLength() == 3 && file.GetPosition() == 3 && file.Flush(),
          "file wrapper write/flush/length");
  Require(file.SetPosition(0, FILE_BEGIN, nullptr), "file wrapper seek");
  char read[3] = {};
  Require(file.Read(read, 3, &count) && count == 3 && memcmp(read, bytes, 3) == 0, "file wrapper read");
  Require(file.Close() && !file.IsValid(), "file wrapper close");
}
}  // namespace

void TestNativeReportBridge() {
  using backup::engine::EventCode;
  using backup::engine::Report;
  backup::ui::DrainNativeReports(Core());
  Core()->GetSystemSet()->entries_in_log_ = 10000;
  CoreObject local;
  Require(local.GetLanguage()->GetLanguagesList() && local.GetLanguage()->ActivateLanguage(L"English"),
          "report presentation language fixture");
  auto* log = local.GetMessages();
  int count = log->GetEntriesCount();
  Report failure{EventCode::failed};
  failure.stage = L"native_rename";
  failure.error = ERROR_SHARING_VIOLATION;
  failure.source = L"fixture source";
  failure.target = L"fixture target";
  std::thread worker([&] {
    backup::ui::QueueNativeReport(failure);
  });
  worker.join();
  Scenario();
  Require(log->GetEntriesCount() == count, "worker report mutated UI log before drain");
  backup::ui::DrainNativeReports(&local);
  Scenario();
  Require(log->GetEntriesCount() == count + 1 && static_cast<Message*>(log->GetEntry(count))->GetIcon() == MICON_ERROR &&
              std::wstring(log->GetEntry(count)->GetDescription()).find(L"native_rename") != std::wstring::npos,
          "UI drain lost structured stage or error severity");
  count = log->GetEntriesCount();
  backup::ui::ConfigureNativeReports(false);
  Report copied{EventCode::copied};
  copied.target = L"fixture copy";
  backup::ui::QueueNativeReport(copied);
  backup::ui::DrainNativeReports(&local);
  Scenario();
  Require(log->GetEntriesCount() == count, "disabled per-file logging emitted a row");
  backup::ui::ConfigureNativeReports(true);
  backup::ui::QueueNativeReport(copied);
  backup::ui::DrainNativeReports(&local);
  Scenario();
  Require(log->GetEntriesCount() == count + 1 &&
              std::wstring(log->GetEntry(count)->GetDescription()).find(L"fixture copy") != std::wstring::npos,
          "enabled per-file logging lost copied destination");
  backup::ui::ConfigureNativeReports(false);
  for (const auto code : {EventCode::copy_summary, EventCode::archive_summary, EventCode::delete_summary}) {
    count = log->GetEntriesCount();
    Report summary{code};
    summary.target = L"summary fixture";
    summary.statistics = {17, 23, 1024};
    summary.output_bytes = 2048;
    backup::ui::QueueNativeReport(summary);
    backup::ui::DrainNativeReports(&local);
    CString format, expected, size;
    const BYTE id = code == EventCode::copy_summary ? 0x31 : (code == EventCode::archive_summary ? 0x32 : 0x34);
    local.GetLanguage()->GetString(LNG_GROUP_MESSAGE, id, &format);
    expected.Format(format.GetString(), L"summary fixture", DWORD64{17}, DWORD64{23});
    CEHelper::MakeBytesSizeString(&size, 1024);
    expected += L" " + size;
    if (code == EventCode::archive_summary) {
      local.GetLanguage()->GetString(LNG_MESSAGE_ARCHIVE_SIZE, &format);
      CEHelper::MakeBytesSizeString(&size, 2048);
      CString archive_size;
      archive_size.Format(format.GetString(), size.GetString());
      expected += archive_size;
    }
    Scenario();
    Require(log->GetEntriesCount() == count + 1 && CString(log->GetEntry(count)->GetDescription()) == expected &&
                static_cast<Message*>(log->GetEntry(count))->GetIcon() == MICON_INFO,
            "file summary lost localization/counts/sizes or was hidden by per-file preference");
  }
  count = log->GetEntriesCount();
  Report finished{EventCode::job_finished};
  finished.source = L"bounded fixture";
  finished.success = true;
  for (size_t i = 0; i < 4100; ++i)
    backup::ui::QueueNativeReport(finished);
  backup::ui::DrainNativeReports(&local);
  Scenario();
  Require(log->GetEntriesCount() == count + 4097 &&
              std::wstring(log->GetEntry(count)->GetDescription()).find(L"queue overflowed") != std::wstring::npos,
          "bounded queue lost overflow evidence or exceeded its ceiling");
  backup::ui::ConfigureNativeReports(Core()->GetSystemSet()->include_copied_files_in_log_ != FALSE);
}

void RunServiceTests() {
  static_assert(sizeof(WindowPlacement) == 52, "persisted window placement layout changed");
  static_assert(sizeof(BitFlags) == sizeof(DWORD), "persisted filter flags layout changed");

  struct Restore {
    BOOL beep = Core()->GetSystemSet()->beep_on_errors_;
    BOOL limit = Core()->GetSystemSet()->entries_in_log_;

    ~Restore() {
      Core()->GetSystemSet()->beep_on_errors_ = beep;
      Core()->GetSystemSet()->entries_in_log_ = limit;
    }
  } restore;

  Core()->GetSystemSet()->beep_on_errors_ = FALSE;
  scenarios = 0;
  const auto root = test_support::UniqueDirectory(L"services");
  TestFixtureIsolation(root);
  TestSettings(root);
  TestMessages();
  TestLanguagePresentation();
  TestUtilities(root);
  TestNativeReportBridge();
  std::cout << "services: " << scenarios
            << " settings/message/localization/utility scenarios passed; isolated profiles and mocked autorun\n";
}
