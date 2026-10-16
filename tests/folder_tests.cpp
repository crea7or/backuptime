#include "stdafx.h"

#include "folder_tests.h"

#include <algorithm>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <stdexcept>
#include <string>

#include "advanced_filter.h"
#include "folder_custom.h"
#include "folders_container.h"
#include "test_support.h"

namespace {
size_t scenarios = 0;

void Require(bool value, const char* message) {
  if (!value)
    throw std::runtime_error(std::string("folder/filter test: ") + message);
}

void Scenario() {
  ++scenarios;
}

std::string Saved(Entry* entry) {
  picojson::object object;
  Require(entry->Save(object), "model save");
  return picojson::value(object).serialize();
}

void AddMask(FiltersContainer* filters, LPCWSTR mask) {
  auto filter = std::make_unique<Filter>();
  filter->SetAlias(mask);
  filters->AddEntry(filter.release());
}

void CheckConfiguredModel(FilesFolder* folder, TYPE_ENTRY type) {
  Require(folder && folder->GetType() == type && std::wstring(folder->GetDescription()) == L"root \u0416" && folder->GetContent() &&
              !folder->GetSubFolders() && folder->GetFilters()->GetMode() == 1 &&
              folder->GetFilters()->GetFlags()->GetFlags() == enFILTERS_HIDDEN && folder->GetFilters()->GetEntriesCount() == 1 &&
              std::wstring(folder->GetFilters()->GetEntry(0)->GetAlias()) == L"*.txt",
          "configured folder/filter fields differ from independent expectations");
  if (type == TYPE_FOLDER)
    Require(std::wstring(folder->GetAlias()) == L"folder \u0416 \u4f60\u597d", "configured literal folder name");
  if (auto* dynamic = dynamic_cast<FolderDynamic*>(folder))
    Require(std::wstring(dynamic->GetConfiguration()) == L"literal \u4f60\u597d", "configured dynamic/custom expression");
  if (auto* custom = dynamic_cast<FolderCustom*>(folder))
    Require(custom->GetCustomType() == CUSTOM_FOLDER_TYPE::REGISTRY && custom->GetHkey() == 2, "configured custom provider/root");
}

void TestModels() {
  FoldersContainer factory;
  const TYPE_ENTRY types[] = {TYPE_FOLDER, TYPE_FOLDER_DYNAMIC, TYPE_FOLDER_CUSTOM};
  size_t discovered = 0;
  for (int id = 0; id <= 255; ++id) {
    std::unique_ptr<Entry> entry(factory.GetNew(static_cast<TYPE_ENTRY>(id)));
    if (entry) {
      Require(std::find(std::begin(types), std::end(types), entry->GetType()) != std::end(types), "untested folder factory type");
      ++discovered;
    }
  }
  Require(discovered == _countof(types), "folder catalog mismatch");
  for (const auto type : types) {
    Scenario();
    std::unique_ptr<Entry> entry(factory.GetNew(type));
    auto* folder = dynamic_cast<FilesFolder*>(entry.get());
    Require(folder && folder->GetType() == type && !folder->GetContent() && folder->GetSubFolders() && folder->GetListItem() == -1 &&
                folder->GetFilters()->GetEntriesCount() == 0,
            "folder defaults");
    folder->SetAlias(L"folder \u0416 \u4f60\u597d");
    folder->SetDescription(L"root \u0416");
    folder->SetContent(TRUE);
    folder->SetSubFolders(FALSE);
    folder->SetListItem(42);
    folder->GetFilters()->SetMode(1);
    folder->GetFilters()->GetFlags()->SetFlag(enFILTERS_HIDDEN, TRUE);
    AddMask(folder->GetFilters(), L"*.txt");
    if (auto* dynamic = dynamic_cast<FolderDynamic*>(folder))
      dynamic->SetConfiguration(L"literal \u4f60\u597d");
    if (auto* custom = dynamic_cast<FolderCustom*>(folder)) {
      custom->SetCustomType(CUSTOM_FOLDER_TYPE::REGISTRY);
      custom->SetHkey(2);
    }
    const auto before = Saved(folder);
    std::unique_ptr<Entry> clone(folder->GetNewCopy());
    auto* copied = dynamic_cast<FilesFolder*>(clone.get());
    Require(copied && copied != folder && copied->GetType() == type && copied->GetListItem() == -1 && Saved(copied) == before,
            "folder clone configuration/UI observer");
    CheckConfiguredModel(copied, type);
    copied->GetFilters()->GetEntry(0)->SetAlias(L"*.changed");
    copied->GetFilters()->SetMode(0);
    copied->SetDescription(L"changed root");
    Require(Saved(folder) == before, "folder clone shared filters/configuration");
    picojson::object object;
    folder->Save(object);
    std::unique_ptr<Entry> loaded(factory.GetNew(type));
    Require(loaded->Load(object) && Saved(loaded.get()) == before, "folder Unicode/options/filter round trip");
    CheckConfiguredModel(dynamic_cast<FilesFolder*>(loaded.get()), type);
    object["sub_folders"] = picojson::value(std::string("invalid"));
    Require(!loaded->Load(object) && Saved(loaded.get()) == before, "malformed folder boolean accepted or changed configuration");
    LVITEM item = {};
    item.mask = LVIF_TEXT | LVIF_IMAGE;
    item.iSubItem = 1;
    folder->GetListDispInfo(&item);
    const int image = type == TYPE_FOLDER ? ICON_FOLDER : type == TYPE_FOLDER_DYNAMIC ? ICON_FOLDER_DYNAMIC : ICON_FOLDER_CUSTOM;
    Require(item.pszText && std::wstring(item.pszText) == L"*.txt" && item.iImage == image, "folder list metadata");
  }
  Scenario();
  Filter filter;
  filter.SetAlias(L"*.\u0416");
  filter.SetListItem(7);
  std::unique_ptr<Entry> copied(filter.GetNewCopy());
  picojson::object object;
  filter.Save(object);
  Filter loaded;
  Require(copied->GetListItem() == -1 && loaded.Load(object) && Saved(&loaded) == Saved(&filter) && object.size() == 1 &&
              filter.GetImage() == ICON_FILTER,
          "name-filter clone/alias-only persistence");
  copied->SetAlias(L"changed");
  Require(std::wstring(filter.GetAlias()) == L"*.\u0416", "filter clone changed original");
  FiltersContainer filters;
  Require(!filters.GetNew(TYPE_FOLDER), "filter factory accepted foreign type");
}

void TestMatching() {
  struct Match {
    LPCWSTR mask;
    LPCWSTR name;
    bool expected;
  };

  const Match matches[] = {{L"*.txt", L"report.TXT", true},
                           {L"a?.txt", L"a1.txt", true},
                           {L"a?.txt", L"a12.txt", false},
                           {L"*.txt;*.log", L"trace.log", true},
                           {L"*.txt", L"file.bin", false},
                           {L"\u0416*", L"\u0416 data", true},
                           {L"*", L"extensionless", true}};
  for (const auto& row : matches) {
    Scenario();
    Filter filter;
    filter.SetAlias(row.mask);
    Require((filter.Match(row.name) != FALSE) == row.expected, "wildcard/case/Unicode match");
  }
  Scenario();
  Filter extension;
  extension.SetAlias(L"TXT");
  Require(extension.CheckExtension(L"txt") && !extension.CheckExtension(L".txt"), "literal extension comparison");
  for (int mode = 0; mode < 2; ++mode) {
    Scenario();
    FiltersContainer empty;
    empty.SetMode(mode);
    Require((empty.CheckThePath(L"any.txt") != FALSE) == (mode == 0), "empty include/exclude policy");
    for (DWORD flags = 0; flags < 8; ++flags) {
      for (DWORD attributes = 0; attributes < 8; ++attributes) {
        for (int name_match = 0; name_match < 2; ++name_match) {
          Scenario();
          FiltersContainer filters;
          filters.SetMode(mode);
          AddMask(&filters, L"*.txt");
          AddMask(&filters, L"*.log");
          filters.GetFlags()->SetFlags(((flags & 1) ? enFILTERS_HIDDEN : 0) | ((flags & 2) ? enFILTERS_SYSTEM : 0) |
                                       ((flags & 4) ? enFILTERS_SYMLINK : 0));
          WIN32_FIND_DATA data = {};
          data.dwFileAttributes = ((attributes & 1) ? FILE_ATTRIBUTE_HIDDEN : 0) | ((attributes & 2) ? FILE_ATTRIBUTE_SYSTEM : 0) |
                                  ((attributes & 4) ? FILE_ATTRIBUTE_REPARSE_POINT : 0);
          wcscpy_s(data.cFileName, name_match ? L"report.txt" : L"report.bin");
          const bool matched = name_match != 0 || (flags & attributes) != 0;
          Require((filters.MatchBy(&data) != FALSE) == matched && (filters.CheckThePath(&data) != FALSE) == (matched == (mode == 1)),
                  "attribute/name include-exclude truth table");
          Require((filters.CheckThePath(data.cFileName) != FALSE) == ((name_match != 0) == (mode == 1)),
                  "name-only check unexpectedly used attributes");
        }
      }
    }
  }
  Scenario();
  FiltersContainer filters;
  AddMask(&filters, L"*.log");
  filters.SetMode(1);
  filters.GetFlags()->SetFlags(enFILTERS_FOLDERS | enFILTERS_HIDDEN | enFILTERS_SYMLINK);
  picojson::object object;
  Require(filters.Save(object, "filters"), "filter container save");
  FiltersContainer loaded;
  Require(loaded.Load(object, "filters") && loaded.GetMode() == 1 && loaded.GetFlags()->GetFlags() == filters.GetFlags()->GetFlags() &&
              loaded.MatchBy(L"trace.LOG"),
          "filter container persistence");
  FiltersContainer clone(filters);
  clone.GetFlags()->SetFlag(enFILTERS_HIDDEN, FALSE);
  clone.GetEntry(0)->SetAlias(L"changed");
  Require(filters.GetFlags()->GetFlag(enFILTERS_HIDDEN) && filters.MatchBy(L"trace.log"), "filter container clone shared flags/entries");
}

class FixedDynamic : public FolderDynamic {
 protected:

  CTime CurrentTime() const override {
    return CTime(2028, 2, 29, 23, 58, 57);
  }
};

void TestDynamic() {
  Scenario();
  FixedDynamic folder;
  folder.SetDescription(L"C:\\backup");
  folder.SetConfiguration(L"%Y-%m-%d_%H-%M-%S");
  Require(std::wstring(folder.GetAlias()) == L"C:\\backup\\2028-02-29_23-58-57", "fixed leap-date folder expansion");
  Scenario();
  folder.SetDescription(L"C:\\backup\\");
  folder.SetConfiguration(L"daily:hour/min\\sec|\"*?");
  Require(std::wstring(folder.GetAlias()) == L"C:\\backup\\daily-hour-min-sec-'+-", "dynamic invalid filename sanitization/root slash");
  Scenario();
  folder.SetConfiguration(L"");
  Require(std::wstring(folder.GetAlias()) == L"C:\\backup\\", "empty dynamic suffix");
}

void TestCustom() {
  Scenario();
  FolderCustom folder;
  folder.SetCustomType(CUSTOM_FOLDER_TYPE::EVENT_RESULT);
  folder.SetConfiguration(L"payload\\\u0416");
  Require(std::wstring(folder.GetAlias()).empty(), "unbound device folder resolved relative path");
  EVENT_RESULT context;
  context.type = TYPE_EVENT_DEVICE;
  context.eventData = L"X:\\";
  folder.SetEventData(context);
  Require(std::wstring(folder.GetAlias()) == L"X:\\payload\\\u0416", "device path binding");
  for (const auto* suffix : {L"..", L"a\\..\\b", L"/root", L"\\root", L"C:other", L"a/../b"}) {
    Scenario();
    folder.SetConfiguration(suffix);
    Require(std::wstring(folder.GetAlias()).empty(), "device suffix escaped source volume");
  }
  Scenario();
  folder.SetConfiguration(L"");
  Require(std::wstring(folder.GetAlias()) == L"X:\\", "empty device suffix rejected");
  FoldersContainer folders;
  folders.AddEntry(folder.GetNewCopy());
  folders.AddEntry(new FilesFolder);
  context.eventData = L"z:\\";
  folders.SetEventData(context);
  Require(std::wstring(folders.GetEntry(0)->GetAlias()) == L"z:\\", "container did not refresh device context");
  context.type = TYPE_EVENT_TIME;
  folders.SetEventData(context);
  Require(std::wstring(folders.GetEntry(0)->GetAlias()).empty(), "container retained stale device binding");

  const std::wstring variable = L"BACKUPTIME_FOLDER_UNIT_" + test_support::UniqueToken();
  test_support::EnvironmentValue environment(variable, L"C:\\fixture \u0416");
  Scenario();
  folder.SetCustomType(CUSTOM_FOLDER_TYPE::ENVIRONMENT);
  folder.SetConfiguration((L"%" + variable + L"%\\nested").c_str());
  Require(std::wstring(folder.GetAlias()) == L"C:\\fixture \u0416\\nested", "environment folder expansion");
  Scenario();
  folder.SetConfiguration(L"");
  Require(std::wstring(folder.GetAlias()).empty(), "empty environment configuration");

  const std::wstring subkey = L"Software\\BackUpTimeUnitFolders\\" + test_support::UniqueToken();
  HKEY key = nullptr;
  DWORD disposition = 0;
  Require(RegCreateKeyEx(HKEY_CURRENT_USER, subkey.c_str(), 0, nullptr, 0, KEY_SET_VALUE, nullptr, &key, &disposition) == ERROR_SUCCESS,
          "registry fixture setup");

  struct RegistryCleanup {
    HKEY key;
    std::wstring path;
    bool owned;

    ~RegistryCleanup() {
      RegCloseKey(key);
      if (owned)
        RegDeleteKey(HKEY_CURRENT_USER, path.c_str());
    }
  } registry{key, subkey, disposition == REG_CREATED_NEW_KEY};

  Require(disposition == REG_CREATED_NEW_KEY, "registry fixture reused an existing key");
  Scenario();
  const wchar_t value[] = L"C:\\registry \u4f60\u597d";
  Require(RegSetValueEx(key, L"folder", 0, REG_SZ, reinterpret_cast<const BYTE*>(value), sizeof(value)) == ERROR_SUCCESS,
          "registry fixture write");
  folder.SetCustomType(CUSTOM_FOLDER_TYPE::REGISTRY);
  folder.SetHkey(0);
  folder.SetDescription(L"folder");
  folder.SetConfiguration(subkey.c_str());
  Require(std::wstring(folder.GetAlias()) == value, "registry folder value");
  folder.SetDescription(L"missing");
  Require(std::wstring(folder.GetAlias()).empty(), "missing registry value resolved");
  Scenario();
  const DWORD number = 42;
  Require(RegSetValueEx(key, L"folder", 0, REG_DWORD, reinterpret_cast<const BYTE*>(&number), sizeof(number)) == ERROR_SUCCESS,
          "registry numeric fixture");
  folder.SetDescription(L"folder");
  Require(std::wstring(folder.GetAlias()).empty(), "nonstring registry value became folder path");
}

class MeasuredFolder : public FilesFolder {
 public:

  DWORD64 Bytes() const {
    return m_dword64Size;
  }

  DWORD64 Files() const {
    return m_dword64Files;
  }

  DWORD64 Folders() const {
    return m_dword64Folders;
  }
};

void TestConstruction() {
  Scenario();
  MeasuredFolder original;
  Require(original.Bytes() == 0 && original.Files() == 0 && original.Folders() == 0, "uncalculated folder statistics are not initialized");
  original.SetListItem(42);
  MeasuredFolder copied(original);
  Require(copied.GetListItem() == -1 && copied.Bytes() == 0 && copied.Files() == 0 && copied.Folders() == 0,
          "direct folder copy inherited an observer or lost initialized statistics");
  Scenario();
  MeasuredFolder assigned;
  assigned.SetListItem(7);
  assigned = original;
  Require(assigned.GetListItem() == 7, "assignment replaced destination's live UI observer");
}

void TestSizeCalculation() {
  Scenario();
  const auto path = test_support::UniqueDirectory(L"folders");
  test_support::Write(path + L"\\file.txt", "abc");
  test_support::Write(path + L"\\file.bin", "12345");
  MeasuredFolder folder;
  folder.SetAlias(path.c_str());
  folder.SetContent(TRUE);
  folder.GetFilters()->SetMode(1);
  AddMask(folder.GetFilters(), L"*.txt");
  Core()->GetSystemSet()->checkFoldersSize = TRUE;
  folder.Calculate();
  Require(folder.Bytes() == 3 && folder.Files() == 1 && *folder.GetInfo(), "calculated size ignored file filter");
  Scenario();
  Core()->GetSystemSet()->checkFoldersSize = FALSE;
  folder.SetInfo(L"retained cached size");
  folder.Calculate();
  Require(std::wstring(folder.GetInfo()) == L"retained cached size", "disabled size calculation touched cache");
}

void TestBackupPolicy() {
  Scenario();
  AdvancedFilter filter;
  FILETIME time = {0, 30000000};
  filter.CalculateFullBackup(&time);
  Require(filter.DoFullBackup(), "default policy not full");
  filter.UpdateValues(&time);
  filter.SetOptionOnlyNewAndModified(TRUE);
  filter.CalculateFullBackup(&time);
  Require(!filter.DoFullBackup(), "unlimited incremental policy repeated full backup");
  Scenario();
  filter.SetOptionCopyFullSourceEveryValue(MAXDWORD);
  filter.SetOptionCopyFullSourceEveryType(enTYPE_BACKUPS_COUNT);
  filter.SetBackupsSinceFullSource(MAXDWORD);
  filter.UpdateValues(&time);
  Require(filter.GetBackupsSinceFullSource() == MAXDWORD, "backup counter wrapped");
  picojson::object valid;
  Require(filter.Save(valid), "backup policy save");
  const std::string before = picojson::value(valid).serialize();
  for (const auto* key :
       {"copy_full_source_every_value", "copy_full_source_every_type", "backups_since_full_source", "time_of_last_backup"}) {
    Scenario();
    auto invalid = valid;
    invalid[key] = picojson::value(int64_t(-1));
    Require(!filter.Load(invalid), "invalid backup policy loaded");
    picojson::object after;
    filter.Save(after);
    Require(picojson::value(after).serialize() == before, "invalid backup policy mutated progress");
  }
}
}  // namespace

void RunFolderTests() {
  struct Restore {
    BOOL sizes = Core()->GetSystemSet()->checkFoldersSize;

    ~Restore() {
      Core()->GetSystemSet()->checkFoldersSize = sizes;
    }
  } restore;

  Core()->GetSystemSet()->checkFoldersSize = FALSE;
  scenarios = 0;
  TestModels();
  TestMatching();
  TestDynamic();
  TestCustom();
  TestConstruction();
  TestSizeCalculation();
  TestBackupPolicy();
  std::cout << "folders/filters: " << scenarios
            << " scenarios passed; fixed clock, isolated HKCU/environment and disposable size fixtures\n";
}
