#include "stdafx.h"

#include "editor_tests.h"

#include <functional>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#include "CESettingsDlg.h"
#include "action_7zip_dialog.h"
#include "action_copy_dialog.h"
#include "action_delete_dialog.h"
#include "action_execute_dialog.h"
#include "action_pause_dialog.h"
#include "action_play_sound_dialog.h"
#include "action_power_dialog.h"
#include "action_show_message_dialog.h"
#include "action_sync_dialog.h"
#include "add_entries_dialog.h"
#include "event_device_dialog.h"
#include "filter_dialog.h"
#include "folder_custom_dialog.h"
#include "folder_dialog.h"
#include "folder_dynamic_dialog.h"
#include "job.h"
#include "message_dialog.h"
#include "schedule_dialog.h"
#include "test_support.h"

namespace {
size_t scenarios = 0;

void Require(bool value, const char* message) {
  if (!value)
    throw std::runtime_error(std::string("editor test: ") + message);
}

void Scenario() {
  ++scenarios;
}

std::string Saved(Entry* entry) {
  picojson::object object;
  Require(entry->Save(object), "model save");
  return picojson::value(object).serialize();
}

std::vector<BYTE> Resource(UINT id) {
  const auto resource = FindResource(AfxGetResourceHandle(), MAKEINTRESOURCE(id), RT_DIALOG);
  Require(resource != nullptr, "dialog resource missing");
  const auto size = SizeofResource(AfxGetResourceHandle(), resource);
  const auto* bytes = static_cast<const BYTE*>(LockResource(LoadResource(AfxGetResourceHandle(), resource)));
  Require(bytes && size >= 16, "truncated dialog resource");
  std::vector<BYTE> copy(bytes, bytes + size);
  const size_t offset = *reinterpret_cast<const WORD*>(bytes + 2) == 0xFFFF ? 12 : 0;
  *reinterpret_cast<DWORD*>(copy.data() + offset) &= ~DWORD(WS_VISIBLE);
  return copy;
}

template <class Dialog>
class Editor : public Dialog {
 public:

  template <class... Args>
  explicit Editor(Args&&... args) : Dialog(std::forward<Args>(args)...) {
  }

  ~Editor() override {
    if (::IsWindow(this->GetSafeHwnd()))
      this->DestroyWindow();
  }

  bool reject = false;
  int rejected = 0;

  void Open() {
    auto resource = Resource(Dialog::IDD);
    Require(this->CreateIndirect(reinterpret_cast<LPCDLGTEMPLATE>(resource.data())), "hidden dialog creation");
  }

  void Apply() {
    this->OnOK();
  }

  void Cancel() {
    this->OnCancel();
  }

 protected:

  void DoDataExchange(CDataExchange* data) override {
    Dialog::DoDataExchange(data);
    if (reject && data->m_bSaveAndValidate) {
      ++rejected;
      AfxThrowUserException();
    }
  }
};

template <class Model, class Dialog>
void TestActionEditor() {
  Model model;
  model.SetAlias(L"original action");
  model.SetDescription(L"old description");
  const auto before = Saved(&model);
  {
    Scenario();
    Editor<Dialog> dialog(&model);
    dialog.Open();
    Require(Saved(&model) == before, "action initialization changed model");
    dialog.SetDlgItemText(IDC_EDIT_ALIAS, L"rejected alias");
    dialog.SetDlgItemText(IDC_EDIT_DESCRIPTION, L"rejected description");
    dialog.reject = true;
    dialog.Apply();
    Require(dialog.rejected == 1 && dialog.m_csAlias == L"rejected alias" && dialog.m_csDescription == L"rejected description" &&
                Saved(&model) == before,
            "action editor ignored rejection after field exchange");
    dialog.Cancel();
    Require(Saved(&model) == before, "cancelled action editor changed model");
  }
  {
    Scenario();
    Editor<Dialog> dialog(&model);
    dialog.Open();
    dialog.SetDlgItemText(IDC_EDIT_ALIAS, L"edited action");
    dialog.SetDlgItemText(IDC_EDIT_DESCRIPTION, L"description \u0416");
    constexpr bool has_info = std::is_same<Model, Action7zip>::value || std::is_same<Model, ActionExecute>::value ||
                              std::is_same<Model, ActionPlaySound>::value || std::is_same<Model, ActionShowMessage>::value;
    if (has_info)
      dialog.SetDlgItemText(IDC_EDIT_INFO, L"payload \u0416 with spaces");
    dialog.Apply();
    Require(std::wstring(model.GetAlias()) == L"edited action" && std::wstring(model.GetDescription()) == L"description \u0416",
            "action editor accepted field mapping");
    if (has_info)
      Require(std::wstring(model.GetInfo()) == L"payload \u0416 with spaces", "action payload/filename field mapping");
  }
}

class PowerDialog : public ActionPowerDialog {
 public:

  BOOL available = TRUE;

  explicit PowerDialog(ActionPower* action) : ActionPowerDialog(action) {
  }

 protected:

  BOOL HibernationAvailable() const override {
    return available;
  }
};

void TestActions() {
  TestActionEditor<ActionCopy, ActionCopyDialog>();
  TestActionEditor<Action7zip, Action7zipDialog>();
  TestActionEditor<ActionDelete, ActionDeleteDialog>();
  TestActionEditor<ActionExecute, ActionExecuteDialog>();
  TestActionEditor<ActionPause, ActionPauseDialog>();
  TestActionEditor<ActionPlaySound, ActionPlaySoundDialog>();
  TestActionEditor<ActionShowMessage, ActionShowMessageDialog>();
  TestActionEditor<ActionPower, PowerDialog>();
  Scenario();
  ActionPower power;
  power.SetHibernate(TRUE);
  Editor<PowerDialog> power_editor(&power);
  power_editor.Open();
  Require(power.IsHibernate() && power_editor.m_ctrlButtonHibernate.GetCheck(), "power initialization consumed hibernate option");
  power_editor.Cancel();
  Require(power.IsHibernate(), "cancelled power editor changed hibernate");
  Scenario();
  {
    Editor<PowerDialog> unavailable(&power);
    unavailable.available = FALSE;
    unavailable.Open();
    Require(!unavailable.m_ctrlButtonHibernate.IsWindowEnabled() && power.IsHibernate(), "unavailable hibernation initialization");
    unavailable.Cancel();
    Require(power.IsHibernate(), "unavailable hibernation cancel changed persisted option");
  }
  for (BOOL hibernate : {FALSE, TRUE}) {
    Scenario();
    Editor<PowerDialog> options(&power);
    options.Open();
    options.m_ctrlButtonHibernate.SetCheck(hibernate);
    options.m_ctrlButtonForce.SetCheck(TRUE);
    options.m_mfcComboCtrl.SetCurSel(1);
    options.Apply();
    Require(power.IsHibernate() == hibernate && power.IsForce() && power.GetOperation() == 1, "power operation/force/hibernate mapping");
  }

  Scenario();
  ActionCopy copy;
  const auto copy_before = Saved(&copy);
  Editor<ActionCopyDialog> copy_editor(&copy);
  copy_editor.Open();
  copy_editor.CheckDlgButton(IDC_10_CHECK_ONLY_NEW_MODIFIED, BST_UNCHECKED);
  copy_editor.CheckDlgButton(IDC_COPY_VERIFY, BST_CHECKED);
  copy_editor.CheckDlgButton(IDC_COPY_ALLOW_DECRYPTED, BST_CHECKED);
  copy_editor.m_ctrlComboBoxFullType.SetCurSel(enTYPE_BACKUPS_HOURS);
  copy_editor.SetDlgItemInt(IDC_10_EDIT_FULL_VALUE, 17);
  copy_editor.reject = true;
  copy_editor.Apply();
  Require(copy_editor.rejected == 1 && copy_editor.verify_ && copy_editor.allow_decrypted_ && copy_editor.m_dwordFullEveryValue == 17 &&
              Saved(&copy) == copy_before,
          "copy policy rejection after DDX published values");
  copy_editor.reject = false;
  copy_editor.Apply();
  Require(!copy.GetOptionOnlyNewAndModified() && copy.GetVerifyContents() && copy.GetAllowDecryptedDestination() &&
              copy.GetOptionCopyFullSourceEveryType() == enTYPE_BACKUPS_HOURS && copy.GetOptionCopyFullSourceEveryValue() == 17,
          "copy policy/verification/EFS mapping");
  Scenario();
  Action7zip archive;
  Editor<Action7zipDialog> archive_editor(&archive);
  archive_editor.Open();
  archive_editor.CheckDlgButton(IDC_16_CHECK_ONLY_NEW_MODIFIED, BST_UNCHECKED);
  archive_editor.m_ctrlComboBoxFullType.SetCurSel(enTYPE_BACKUPS_DAYS);
  archive_editor.SetDlgItemInt(IDC_16_EDIT_FULL_VALUE, 23);
  archive_editor.Apply();
  Require(!archive.GetOptionOnlyNewAndModified() && archive.GetOptionCopyFullSourceEveryType() == enTYPE_BACKUPS_DAYS &&
              archive.GetOptionCopyFullSourceEveryValue() == 23,
          "archive incremental policy mapping");
  Scenario();
  ActionSync sync;
  auto source = std::make_unique<FilesFolder>();
  source->SetAlias(L"C:\\unit-source");
  sync.GetSourceFolders()->AddEntry(source.release());
  auto target = std::make_unique<FilesFolder>();
  target->SetAlias(L"C:\\unit-target");
  sync.GetDestinationFolders()->AddEntry(target.release());
  Editor<ActionSyncDialog> mirror(&sync);
  mirror.Open();
  const auto mirror_before = Saved(&sync);
  mirror.SetDlgItemText(IDC_EDIT_ALIAS, L"edited mirror");
  mirror.CheckDlgButton(IDC_40_DELETE_EXTRA, BST_UNCHECKED);
  mirror.CheckDlgButton(IDC_40_READ_ONLY, BST_CHECKED);
  mirror.CheckDlgButton(IDC_10_CHECK_ONLY_NEW_MODIFIED, BST_UNCHECKED);
  mirror.CheckDlgButton(IDC_COPY_VERIFY, BST_CHECKED);
  mirror.CheckDlgButton(IDC_COPY_ALLOW_DECRYPTED, BST_CHECKED);
  mirror.reject = true;
  mirror.Apply();
  Require(mirror.rejected == 1 && mirror.m_csAlias == L"edited mirror" && Saved(&sync) == mirror_before,
          "sync editor published rejected exchanged fields");
  mirror.reject = false;
  mirror.Apply();
  Require(std::wstring(sync.GetAlias()) == L"edited mirror" && !sync.GetDeleteExtra() && sync.GetReplaceReadOnly() &&
              !sync.GetOptionOnlyNewAndModified() && sync.GetVerifyContents() && sync.GetAllowDecryptedDestination(),
          "sync editor mirror/verification/EFS option DDX");
  Scenario();
  ActionPause pause;
  Editor<ActionPauseDialog> pause_editor(&pause);
  pause_editor.Open();
  pause_editor.m_dwordMilliseconds = MAXDWORD;
  pause_editor.UpdateData(FALSE);
  pause_editor.Apply();
  Require(pause.GetPause() == MAXDWORD, "pause duration DDX truncated");
  Scenario();
  ActionExecute execute;
  Editor<ActionExecuteDialog> execute_editor(&execute);
  execute_editor.Open();
  execute_editor.m_csArguments = L"--name \"\u0416 space\"";
  execute_editor.UpdateData(FALSE);
  execute_editor.Apply();
  Require(std::wstring(execute.GetArguments()) == L"--name \"\u0416 space\"", "execute arguments DDX");
  Scenario();
  ActionDelete remove;
  Editor<ActionDeleteDialog> removal(&remove);
  removal.Open();
  removal.m_boolDeleteFolders = FALSE;
  removal.m_boolDeleteReadOnly = TRUE;
  removal.UpdateData(FALSE);
  removal.Apply();
  Require(!remove.GetOptionDeleteFolders() && remove.GetOptionDeleteReadOnly(), "delete options DDX");
}

void TestFolders() {
  Scenario();
  FolderCustom custom;
  custom.SetCustomType(CUSTOM_FOLDER_TYPE::REGISTRY);
  custom.SetConfiguration(L"Software\\BackUpTimeUnitMissing");
  custom.SetDescription(L"folder value");
  custom.SetHkey(2);
  Editor<FolderCustomDialog> registry(&custom);
  Require(registry.m_csRegistryPath == custom.GetConfiguration(), "registry editor lost persisted configuration at construction");
  registry.Open();
  const auto before = Saved(&custom);
  registry.SetDlgItemText(IDC_0F_EDIT_KEY_PATH, L"rejected path");
  registry.reject = true;
  registry.Apply();
  Require(registry.rejected == 1 && Saved(&custom) == before, "custom editor ignored validation");
  registry.reject = false;
  registry.SetDlgItemText(IDC_0F_EDIT_KEY_PATH, L"Software\\EditedFixture");
  registry.Apply();
  Require(std::wstring(custom.GetConfiguration()) == L"Software\\EditedFixture" && custom.GetHkey() == 2,
          "registry editor field/root mapping");

  Scenario();
  FolderDynamic dynamic;
  dynamic.SetDescription(L"C:\\fixture");
  dynamic.SetConfiguration(L"%Y");
  Editor<FolderDynamicDialog> date(&dynamic);
  date.Open();
  const auto date_before = Saved(&dynamic);
  date.SetDlgItemText(IDC_0D_EDIT_CONFIGURATION, L"rejected");
  date.reject = true;
  date.Apply();
  Require(date.rejected == 1 && Saved(&dynamic) == date_before, "dynamic editor ignored validation");
  date.reject = false;
  date.SetDlgItemText(IDC_0D_EDIT_CONFIGURATION, L"%Y-%m-%d");
  date.Apply();
  Require(std::wstring(dynamic.GetConfiguration()) == L"%Y-%m-%d", "date configuration DDX");

  Scenario();
  FilesFolder folder;
  folder.SetAlias(L"C:\\fixture");
  const auto folder_before = Saved(&folder);
  {
    Editor<FolderDialog> editor(&folder);
    editor.Open();
    editor.CheckDlgButton(IDC_09_CHECK_ONLY_CONTENT, BST_CHECKED);
    editor.SendMessage(WM_COMMAND,
                       MAKEWPARAM(IDC_09_CHECK_ONLY_CONTENT, BN_CLICKED),
                       reinterpret_cast<LPARAM>(editor.GetDlgItem(IDC_09_CHECK_ONLY_CONTENT)->GetSafeHwnd()));
    editor.CheckDlgButton(IDC_09_CHECK_FILTER_SYMLINKS, BST_CHECKED);
    editor.SendMessage(WM_COMMAND,
                       MAKEWPARAM(IDC_09_CHECK_FILTER_SYMLINKS, BN_CLICKED),
                       reinterpret_cast<LPARAM>(editor.GetDlgItem(IDC_09_CHECK_FILTER_SYMLINKS)->GetSafeHwnd()));
    Require(Saved(&folder) == folder_before, "folder checkbox preview changed live model before OK");
    editor.Cancel();
    Require(Saved(&folder) == folder_before, "folder cancellation published options");
  }
  Scenario();
  Editor<FolderDialog> editor(&folder);
  editor.Open();
  editor.m_boolFilterFolders = FALSE;
  editor.m_boolFilterSymLinks = TRUE;
  editor.m_boolContentOnly = TRUE;
  editor.UpdateData(FALSE);
  editor.reject = true;
  editor.Apply();
  Require(editor.rejected == 1 && Saved(&folder) == folder_before, "folder editor ignored validation");
  editor.reject = false;
  editor.Apply();
  Require(folder.GetContent() && folder.GetFilters()->GetFlags()->GetFlag(enFILTERS_SYMLINK) &&
              !folder.GetFilters()->GetFlags()->GetFlag(enFILTERS_FOLDERS),
          "folder link/name filter mapping");

  Scenario();
  Filter filter;
  filter.SetAlias(L"*.txt");
  Editor<FilterDialog> mask(&filter);
  mask.Open();
  mask.SetDlgItemText(IDC_0A_EDIT_MASK, L"*.rejected");
  mask.reject = true;
  mask.Apply();
  Require(mask.rejected == 1 && std::wstring(filter.GetAlias()) == L"*.txt", "filter editor ignored validation");
  mask.reject = false;
  mask.SetDlgItemText(IDC_0A_EDIT_MASK, L"*.log");
  mask.Apply();
  Require(std::wstring(filter.GetAlias()) == L"*.log", "filter mask DDX");
}

void TestOtherEditors() {
  Scenario();
  EventDevice event;
  event.SetAlias(L"original event");
  Editor<EventDeviceDialog> device(&event);
  device.Open();
  const auto before = Saved(&event);
  device.SetDlgItemText(IDC_EDIT_ALIAS, L"rejected event");
  device.reject = true;
  device.Apply();
  Require(device.rejected == 1 && Saved(&event) == before, "device editor ignored validation");
  device.reject = false;
  device.SetDlgItemText(IDC_EDIT_ALIAS, L"edited device");
  device.CheckDlgButton(IDC_20_CHECK_DISCONNECTED, BST_CHECKED);
  device.CheckDlgButton(IDC_20_CHECK_NAME, BST_CHECKED);
  device.SetDlgItemText(IDC_20_EDIT_NAME, L"backup*");
  device.Apply();
  Require(event.GetStateFilter(DEVICE_STATE::DISCONNECTED) && event.GetDeviceName() == L"backup*" &&
              std::wstring(event.GetAlias()) == L"edited device",
          "device editor state/name mapping");

  Scenario();
  Editor<CESettingsDlg> settings;
  settings.Open();
  const BOOL old_grid = Core()->GetInterfaceSet()->listCtrlGrid;
  settings.CheckDlgButton(IDC_0C_CHECK_SHOW_GRID, old_grid ? BST_UNCHECKED : BST_CHECKED);
  settings.reject = true;
  settings.Apply();
  Require(settings.rejected == 1 && settings.listCtrlGrid == !old_grid && Core()->GetInterfaceSet()->listCtrlGrid == old_grid,
          "settings ignored rejection after DDX");
  settings.reject = false;
  settings.CheckDlgButton(IDC_0C_CHECK_SHOW_GRID, old_grid ? BST_UNCHECKED : BST_CHECKED);
  settings.SetDlgItemInt(IDC_0C_EDIT_LOG_SIZE, 123);
  settings.Apply();
  Require(Core()->GetInterfaceSet()->listCtrlGrid == !old_grid && Core()->GetSystemSet()->entriesInLog == 123, "settings field mapping");

  Scenario();
  Schedule schedule;
  schedule.SetAlias(L"original schedule");
  Editor<ScheduleDialog> schedule_editor(&schedule);
  schedule_editor.Open();
  schedule_editor.SetDlgItemText(IDC_EDIT_ALIAS, L"edited schedule");
  schedule_editor.CheckDlgButton(IDC_07_CHECK_DELETE_AFTER, BST_CHECKED);
  schedule_editor.Apply();
  Require(std::wstring(schedule.GetAlias()) == L"edited schedule" && schedule.IsDeleteAfterEvent(), "schedule field mapping");

  Scenario();
  ActionsContainer source, destination;
  auto pause = std::make_unique<ActionPause>();
  pause->SetAlias(L"selected action");
  source.AddEntry(pause.release());
  Editor<AddEntriesDialog> selection(&source, &destination);
  selection.Open();
  selection.m_mfcListCtrl.SetItemState(0, LVIS_SELECTED, LVIS_SELECTED);
  selection.Apply();
  Require(destination.GetEntriesCount() == 1 && destination.GetEntry(0) != source.GetEntry(0) &&
              std::wstring(destination.GetEntry(0)->GetAlias()) == L"selected action",
          "add-entry selection did not clone");

  Scenario();
  Message message(L"message \u0416");
  Editor<MessageDialog> viewer(&message);
  viewer.Open();
  CString text;
  viewer.GetDlgItemText(IDC_0B_TEXT, text);
  Require(text == message.GetDescription(), "message viewer text");
}

void TestDependentControls() {
  Scenario();
  CWnd host;
  Require(host.CreateEx(0, AfxRegisterWndClass(0), L"hidden dependencies", WS_OVERLAPPED, CRect(0, 0, 300, 200), nullptr, 0),
          "dependency host");
  CButton dependent;
  CEAdvButton checkbox;
  Require(dependent.Create(L"dependent", WS_CHILD | BS_PUSHBUTTON, CRect(0, 0, 100, 30), &host, IDC_TEST_DEPENDENT_BUTTON) &&
              checkbox.Create(L"enable", WS_CHILD | BS_AUTOCHECKBOX, CRect(0, 30, 100, 60), &host, IDC_TEST_ENABLE_CHECKBOX),
          "dependency controls");
  checkbox.AddControlToList(1);
  checkbox.SetCheck(FALSE);
  Require(!dependent.IsWindowEnabled(), "unchecked dependency remains enabled");
  checkbox.SetCheck(TRUE);
  Require(dependent.IsWindowEnabled(), "checked dependency disabled");
  Scenario();
  checkbox.SetInvert(TRUE);
  checkbox.SetCheck(TRUE);
  Require(!dependent.IsWindowEnabled(), "inverted dependency enabled");
  checkbox.SetCheck(FALSE);
  Require(dependent.IsWindowEnabled(), "inverted dependency disabled");
  checkbox.ClearList();
  checkbox.SetCheck(TRUE);
  Require(dependent.IsWindowEnabled(), "cleared dependency list changed control");
  checkbox.DestroyWindow();
  dependent.DestroyWindow();
  host.DestroyWindow();
}

void TestNativeValidation() {
  for (UINT invalid : {UINT(0), UINT(1048901)}) {
    Scenario();
    const auto old_limit = Core()->GetSystemSet()->entriesInLog;
    const auto old_grid = Core()->GetInterfaceSet()->listCtrlGrid;
    Editor<CESettingsDlg> dialog;
    dialog.Open();
    dialog.CheckDlgButton(IDC_0C_CHECK_SHOW_GRID, old_grid ? BST_UNCHECKED : BST_CHECKED);
    dialog.SetDlgItemInt(IDC_0C_EDIT_LOG_SIZE, invalid);
    {
      test_support::ValidationMessages prompts;
      dialog.Apply();
      Require(prompts.texts.size() == 1 && !prompts.texts.front().empty(), "native log-limit DDV did not reject boundary");
    }
    Require(dialog.listCtrlGrid == !old_grid && Core()->GetInterfaceSet()->listCtrlGrid == old_grid &&
                Core()->GetSystemSet()->entriesInLog == old_limit,
            "native DDV failure published earlier exchanged fields");
    dialog.Cancel();
  }

  Scenario();
  ActionCopy copy;
  const auto before = Saved(&copy);
  Editor<ActionCopyDialog> dialog(&copy);
  dialog.Open();
  dialog.SetDlgItemText(IDC_EDIT_ALIAS, L"rejected native value");
  dialog.SetDlgItemInt(IDC_10_EDIT_FULL_VALUE, 1048577);
  {
    test_support::ValidationMessages prompts;
    dialog.Apply();
    Require(prompts.texts.size() == 1, "native full-backup DDV did not reject upper boundary");
  }
  Require(dialog.m_csAlias == L"rejected native value" && Saved(&copy) == before, "native backup DDV failure published alias/options");
  dialog.Cancel();
}

class CopyEdit : public ActionCopy {
 public:

  std::function<INT_PTR(ActionCopy*)> edit;

 protected:

  INT_PTR RunCopyEditor(ActionCopy* draft) override {
    return edit(draft);
  }
};

class ArchiveEdit : public Action7zip {
 public:

  std::function<INT_PTR(Action7zip*)> edit;

 protected:

  INT_PTR RunArchiveEditor(Action7zip* draft) override {
    return edit(draft);
  }
};

class DeleteEdit : public ActionDelete {
 public:

  std::function<INT_PTR(ActionDelete*)> edit;

 protected:

  INT_PTR RunDeleteEditor(ActionDelete* draft) override {
    return edit(draft);
  }
};

FoldersContainer* EditorDestinations(ActionCopy* model) {
  return model->GetDestinationFolders();
}

FoldersContainer* EditorDestinations(Action7zip* model) {
  return model->GetDestinationFolders();
}

FoldersContainer* EditorDestinations(ActionDelete*) {
  return nullptr;
}

template <class Model>
void TestNestedEditorDraft() {
  for (INT_PTR result : {INT_PTR(IDCANCEL), INT_PTR(-1), INT_PTR(IDOK), INT_PTR(0)}) {
    Scenario();
    Model model;
    model.SetListItem(42);
    auto folder = std::make_unique<FilesFolder>();
    folder->SetAlias(L"C:\\original");
    auto filter = std::make_unique<Filter>();
    filter->SetAlias(L"*.txt");
    folder->GetFilters()->AddEntry(filter.release());
    model.GetSourceFolders()->AddEntry(folder.release());
    if (auto* destinations = EditorDestinations(&model))
      destinations->AddEntry(new FilesFolder(L"C:\\original-target"));
    const auto before = Saved(&model);
    model.edit = [&](auto* draft) -> INT_PTR {
      draft->GetSourceFolders()->GetEntry(0)->SetAlias(L"C:\\edited");
      auto* edited = static_cast<FilesFolder*>(draft->GetSourceFolders()->GetEntry(0));
      edited->GetFilters()->GetEntry(0)->SetAlias(L"*.log");
      auto added = std::make_unique<FilesFolder>();
      added->SetAlias(L"C:\\added");
      draft->GetSourceFolders()->AddEntry(added.release());
      if (auto* destinations = EditorDestinations(draft)) {
        destinations->DeleteAll();
        destinations->AddEntry(new FilesFolder(L"C:\\edited-target"));
      }
      Require(Saved(&model) == before && draft != &model, "nested action editor mutated live folders before acceptance");
      draft->GetSourceFolders()->DeleteEntry(draft->GetSourceFolders()->GetEntry(0));
      if (result == 0)
        throw std::runtime_error("injected nested editor failure");
      return result;
    };
    bool threw = false;
    BOOL accepted = FALSE;
    try {
      accepted = model.Edit(0);
    } catch (const std::runtime_error& error) {
      if (std::string(error.what()) != "injected nested editor failure")
        throw;
      threw = true;
    }
    Require(threw == (result == 0) && (accepted != FALSE) == (result == IDOK), "nested editor result/exception contract");
    Require(model.GetListItem() == 42, "editor replaced live UI observer");
    if (result == IDOK) {
      Require(model.GetSourceFolders()->GetEntriesCount() == 1 &&
                  std::wstring(model.GetSourceFolders()->GetEntry(0)->GetAlias()) == L"C:\\added",
              "accepted nested folder changes lost");
      if (auto* destinations = EditorDestinations(&model))
        Require(destinations->GetEntriesCount() == 1 && std::wstring(destinations->GetEntry(0)->GetAlias()) == L"C:\\edited-target",
                "accepted target folder changes lost");
    } else
      Require(Saved(&model) == before, "cancelled/failed/throwing nested editor published folders");
  }
}

template <class Model>
void TestEditorProgress() {
  Scenario();
  Model model;
  model.GetSourceFolders()->AddEntry(new FilesFolder(L"C:\\original"));
  Schedule schedule;
  schedule.GetActions()->AddEntry(model.GetNewCopy());
  auto* original = dynamic_cast<AdvancedFilter*>(schedule.GetActions()->GetEntry(0));
  // Bind a real worker snapshot to this model's progress, as Job::SetSchedule does.
  Job worker;
  worker.SetSchedule(&schedule);
  auto* snapshot = dynamic_cast<AdvancedFilter*>(const_cast<Entry*>(worker.GetActions()->GetEntry(0)));
  model.RestoreProgress(original->CaptureProgress());
  FILETIME completed = {12345678, 30000000};
  model.edit = [&](auto* draft) {
    draft->GetSourceFolders()->GetEntry(0)->SetAlias(L"C:\\edited");
    snapshot->UpdateValues(&completed);
    return IDOK;
  };
  Require(model.Edit(0), "progress edit acceptance");
  const auto accepted = model.GetTimeOfLastBackup();
  Require(CompareFileTime(&accepted, &completed) == 0, "editor lost worker progress during acceptance");
  ++completed.dwLowDateTime;
  snapshot->UpdateValues(&completed);
  const auto after = model.GetTimeOfLastBackup();
  Require(CompareFileTime(&after, &completed) == 0, "editor detached later worker progress");

  Scenario();
  model.edit = [&](auto* draft) {
    draft->GetSourceFolders()->DeleteAll();
    ++completed.dwLowDateTime;
    snapshot->UpdateValues(&completed);
    return IDCANCEL;
  };
  Require(!model.Edit(0) && model.GetSourceFolders()->GetEntriesCount() == 1 &&
              std::wstring(model.GetSourceFolders()->GetEntry(0)->GetAlias()) == L"C:\\edited",
          "cancelled edit published folders");
  const auto cancelled = model.GetTimeOfLastBackup();
  Require(CompareFileTime(&cancelled, &completed) == 0, "cancelled editor discarded concurrent worker progress");
}
}  // namespace

void RunEditorTests() {
  struct Restore {
    CESettingsSystem system = *Core()->GetSystemSet();
    CESettingsInterface ui = *Core()->GetInterfaceSet();
    CESettingsWindows windows = *Core()->GetWindowsSet();

    ~Restore() {
      *Core()->GetSystemSet() = system;
      *Core()->GetInterfaceSet() = ui;
      *Core()->GetWindowsSet() = windows;
    }
  } restore;

  Core()->GetSystemSet()->LoadSettings();
  Core()->GetInterfaceSet()->LoadSettings();
  Core()->GetSystemSet()->checkFoldersSize = FALSE;
  Core()->GetSystemSet()->beepOnErrors = FALSE;
  Require(AfxInitRichEditEx(), "RichEdit initialization");
  scenarios = 0;
  TestActions();
  TestFolders();
  TestOtherEditors();
  TestNativeValidation();
  TestNestedEditorDraft<CopyEdit>();
  TestNestedEditorDraft<ArchiveEdit>();
  TestNestedEditorDraft<DeleteEdit>();
  TestEditorProgress<CopyEdit>();
  TestEditorProgress<ArchiveEdit>();
  TestDependentControls();
  std::cout << "editors: " << scenarios << " hidden initialization/validation/accept/cancel scenarios passed\n";
}
