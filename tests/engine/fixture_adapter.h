#pragma once

// Compatibility builders for ported regression inputs. Execution always calls
// the production headless engine; no MFC, Core or resource surrogate is provided.
#include <Shlwapi.h>

#include <filesystem>
#include <fstream>
#include <functional>
#include <iostream>
#include <set>
#include <stdexcept>

#include "../../7zip/7zip/Archive/IArchive.h"
#include "../../7zip/Common/MyCom.h"
#include "../../engine/job.h"
#include "../../engine/native_helpers.h"
#include "../../item_file.h"
#include "../../items_container.h"

inline std::atomic<size_t> native_checks{0};

inline void Check(bool value, const char* message) {
  ++native_checks;
  if (!value)
    throw std::runtime_error(message);
}

enum { enFILTERS_FOLDERS = 1, enFILTERS_HIDDEN = 2, enFILTERS_SYSTEM = 4, enFILTERS_SYMLINK = 8 };

struct Flags {
  DWORD value = 0;

  DWORD GetFlags() {
    return value;
  }

  void SetFlags(DWORD bits) {
    value = bits;
  }

  void SetFlag(DWORD flag, BOOL enabled) {
    if (enabled)
      value |= flag;
    else
      value &= ~flag;
  }

  BOOL GetFlag(DWORD flag) {
    return (value & flag) != 0;
  }
};

inline std::string Utf8(const std::wstring& text) {
  if (text.empty())
    return {};
  const int size =
      WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), nullptr, 0, nullptr, nullptr);
  Check(size > 0, "fixture UTF-8 sizing");
  std::string value(size, '\0');
  Check(WideCharToMultiByte(CP_UTF8, WC_ERR_INVALID_CHARS, text.data(), static_cast<int>(text.size()), &value[0], size, nullptr, nullptr) ==
            size,
        "fixture UTF-8 conversion");
  return value;
}

class Filter {
 public:

  void SetAlias(LPCWSTR value) {
    alias_ = value;
  }

  std::wstring alias_;
};

class Filters {
 public:

  Filters() = default;

  Filters(const Filters& other) : flags_(other.flags_), exclude_(other.exclude_) {
    for (const auto& value : other.values_)
      values_.emplace_back(new Filter(*value));
  }

  Filters& operator=(const Filters& other) {
    if (this != &other) {
      Filters copy(other);
      std::swap(flags_, copy.flags_);
      std::swap(exclude_, copy.exclude_);
      values_.swap(copy.values_);
    }
    return *this;
  }

  void AddEntry(Filter* value) {
    values_.emplace_back(value);
  }

  Flags* GetFlags() {
    return &flags_;
  }

  void SetMode(int mode) {
    exclude_ = mode == 0;
  }

  Flags flags_;
  bool exclude_ = true;
  std::vector<std::unique_ptr<Filter>> values_;
};

class FilesFolder : public backup::engine::FolderSource, public backup::engine::SelectionFilter {
 public:

  explicit FilesFolder(LPCWSTR path = L"") : path_(path) {
  }

  LPCWSTR Path() override {
    return path_.c_str();
  }

  LPCWSTR GetAlias() {
    return Path();
  }

  void SetAlias(LPCWSTR path) {
    path_ = path;
  }

  void SetContent(BOOL content) {
    content_ = content;
  }

  void SetSubFolders(BOOL recursive) {
    recursive_ = recursive;
  }

  BOOL ContentOnly() override {
    return content_;
  }

  BOOL Recursive() override {
    return recursive_;
  }

  Filters* GetFilters() {
    return &filters_;
  }

  backup::engine::SelectionFilter* Filter() override {
    return this;
  }

  bool FilterFolders() override {
    return filters_.flags_.GetFlag(enFILTERS_FOLDERS) != FALSE;
  }

  picojson::object Save() const {
    picojson::array masks;
    for (const auto& value : filters_.values_)
      masks.emplace_back(picojson::object{{"type", picojson::value(int64_t{6})}, {"alias", picojson::value(Utf8(value->alias_))}});
    return {{"type", picojson::value(int64_t{5})},
            {"alias", picojson::value(Utf8(path_))},
            {"filters", picojson::value(masks)},
            {"content_only", picojson::value(content_ != FALSE)},
            {"sub_folders", picojson::value(recursive_ != FALSE)},
            {"filters_flags", picojson::value(static_cast<int64_t>(filters_.flags_.value))},
            {"filters_exclude_mode", picojson::value(filters_.exclude_)}};
  }

  BOOL Accept(WIN32_FIND_DATA* data) override {
    backup::domain::Definition definition;
    Check(backup::domain::Definition::Load(Save(), &definition), "fixture filter definition");
    backup::engine::ResolvedFolder resolved(definition, path_);
    return resolved.Accept(data);
  }

 private:

  std::wstring path_;
  BOOL content_ = FALSE, recursive_ = TRUE;
  Filters filters_;
};

class FoldersContainer {
 public:

  FoldersContainer() = default;

  FoldersContainer(const FoldersContainer& other) {
    for (const auto& value : other.values_)
      values_.emplace_back(new FilesFolder(*value));
  }

  FoldersContainer& operator=(const FoldersContainer& other) {
    if (this != &other) {
      FoldersContainer copy(other);
      values_.swap(copy.values_);
    }
    return *this;
  }

  void AddEntry(FilesFolder* value) {
    values_.emplace_back(value);
  }

  FilesFolder* GetEntry(int i) {
    return values_.at(i).get();
  }

  int GetEntriesCount() {
    return static_cast<int>(values_.size());
  }

  void DeleteEntry(FilesFolder* folder) {
    values_.erase(std::find_if(values_.begin(), values_.end(), [folder](const auto& value) {
      return value.get() == folder;
    }));
  }

  void DeleteAll() {
    values_.clear();
  }

  picojson::array Save() const {
    picojson::array result;
    for (const auto& value : values_)
      result.emplace_back(value->Save());
    return result;
  }

  std::vector<std::unique_ptr<FilesFolder>> values_;
};

class Job : public backup::engine::Cancellation {
 public:

  bool IsCancelled() const override {
    return cancelled_.load();
  }

  void RequestCancel() {
    cancelled_ = true;
  }

 private:

  std::atomic<bool> cancelled_{false};
};
class FixtureAction;

class FixtureRuntime : public backup::engine::WindowsRuntime {
 public:

  explicit FixtureRuntime(FixtureAction* action) : WindowsRuntime(L""), action_(action) {
  }

  void Emit(const backup::engine::Report&) override {
  }

  bool ExternalAction(const backup::domain::Definition&, const backup::engine::Cancellation&) override {
    throw std::runtime_error("unexpected external action");
  }

  bool WriteArchive(CE7Zip* archive, LPCWSTR path) override;
  void Checkpoint(size_t, file_ops::Checkpoint point, const std::wstring& path) override;

 private:

  FixtureAction* action_;
};

class FixtureAction : public AdvancedFilter, public backup::engine::Transfer {
 public:

  explicit FixtureAction(backup::domain::Kind kind) : kind_(kind) {
  }

  virtual ~FixtureAction() = default;

  FoldersContainer* GetSourceFolders() {
    return &source_;
  }

  FoldersContainer* GetDestinationFolders() {
    return &target_;
  }

  void SetInfo(LPCWSTR info) {
    info_ = info;
  }

  void SetVerifyContents(BOOL value) {
    verify_ = value;
  }

  BOOL GetVerifyContents() const {
    return verify_;
  }

  void SetAllowDecryptedDestination(BOOL value) {
    decrypted_ = value;
  }

  BOOL GetAllowDecryptedDestination() const {
    return decrypted_;
  }

  void SetDeleteExtra(BOOL value) {
    delete_extra_ = value;
  }

  BOOL GetDeleteExtra() const {
    return delete_extra_;
  }

  void SetReplaceReadOnly(BOOL value) {
    read_only_ = value;
  }

  BOOL GetReplaceReadOnly() const {
    return read_only_;
  }

  void SetOptionDeleteFolders(BOOL value) {
    delete_folders_ = value;
  }

  void SetOptionDeleteReadOnly(BOOL value) {
    delete_read_only_ = value;
  }

  const backup::engine::ScanStatistics& GetScanStatistics() const {
    return statistics_;
  }

  bool Save(picojson::object& fields) override {
    AdvancedFilter::Save(fields);
    fields["type"] = picojson::value(static_cast<int64_t>(kind_));
    fields["info"] = picojson::value(Utf8(info_));
    fields["source_folders"] = picojson::value(source_.Save());
    if (kind_ != backup::domain::Kind::remove)
      fields["destination_folders"] = picojson::value(target_.Save());
    fields["copy_verify_contents"] = picojson::value(verify_ != FALSE);
    fields["copy_allow_decrypted_destination"] = picojson::value(decrypted_ != FALSE);
    fields["sync_delete_extra"] = picojson::value(delete_extra_ != FALSE);
    fields["sync_replace_read_only"] = picojson::value(read_only_ != FALSE);
    fields["delete_folders"] = picojson::value(delete_folders_ != FALSE);
    fields["delete_read_only"] = picojson::value(delete_read_only_ != FALSE);
    return true;
  }

  bool Load(picojson::object& fields) override {
    if (!backup::domain::ValidateFields(fields) || !AdvancedFilter::Load(fields))
      return false;
    verify_ = picojson::getBool(fields, "copy_verify_contents", false);
    decrypted_ = picojson::getBool(fields, "copy_allow_decrypted_destination", true);
    return true;
  }

  BOOL StartAction(const Job* cancellation) {
    picojson::object json;
    Save(json);
    backup::domain::Definition action;
    if (!backup::domain::Definition::Load(json, &action))
      return FALSE;
    statistics_ = {};
    FixtureRuntime runtime(this);
    const bool success = backup::engine::ExecuteFile(action, runtime, cancellation, {}, this, 0, &statistics_);
    return success ? TRUE : FALSE;
  }

  backup::engine::TransferOptions Options() override {
    backup::engine::TransferOptions options;
    options.only_changed = GetOptionOnlyNewAndModified();
    options.full_backup = DoFullBackup();
    options.last_backup = GetTimeOfLastBackup();
    options.verify_contents = verify_;
    options.allow_decrypted = decrypted_;
    options.delete_extra = delete_extra_;
    options.replace_read_only = read_only_;
    return options;
  }

  void CountFileCopied() override {
  }

  void CountFileNotCopied() override {
  }

  void AddCopiedSize(DWORD64) override {
  }

  using Checkpoint = file_ops::Checkpoint;

  void Dispatch(Checkpoint point, const std::wstring& path) {
    if (kind_ == backup::domain::Kind::sync)
      OnCheckpoint(point, path);
    else
      OnFileCheckpoint(point, path);
  }

  virtual BOOL WriteArchive(CE7Zip* archive, LPCWSTR path) {
    return archive->CloseArhive(path);
  }

 protected:

  virtual void OnCheckpoint(Checkpoint, const std::wstring&) {
  }

  backup::domain::Kind kind_;

 private:

  FoldersContainer source_, target_;
  std::wstring info_;
  BOOL verify_ = FALSE, decrypted_ = FALSE, delete_extra_ = TRUE, read_only_ = FALSE, delete_folders_ = TRUE, delete_read_only_ = TRUE;
  backup::engine::ScanStatistics statistics_;
};

class ActionCopy : public FixtureAction {
 public:

  ActionCopy() : FixtureAction(backup::domain::Kind::copy) {
  }
};

class ActionSync : public ActionCopy {
 public:

  ActionSync() {
    kind_ = backup::domain::Kind::sync;
    SetOptionOnlyNewAndModified(TRUE);
  }
};

class ActionDelete : public FixtureAction {
 public:

  ActionDelete() : FixtureAction(backup::domain::Kind::remove) {
  }
};

class Action7zip : public FixtureAction {
 public:

  Action7zip() : FixtureAction(backup::domain::Kind::archive) {
  }
};

inline bool FixtureRuntime::WriteArchive(CE7Zip* archive, LPCWSTR path) {
  return action_->WriteArchive(archive, path) != FALSE;
}

inline void FixtureRuntime::Checkpoint(size_t, file_ops::Checkpoint point, const std::wstring& path) {
  action_->Dispatch(point, path);
}

struct CEFile {
  static BOOL IsExist(LPCWSTR path) {
    return GetFileAttributesW(path) != INVALID_FILE_ATTRIBUTES;
  }

  static BOOL CreateFolder(LPCWSTR path) {
    std::error_code error;
    std::filesystem::create_directories(path, error);
    return !error && std::filesystem::is_directory(path, error);
  }

  static BOOL GetStatus(LPCWSTR path, WIN32_FIND_DATA* data) {
    return backup::engine::Status(path, data);
  }

  static BOOL IsDots(LPCWSTR name) {
    return backup::engine::IsDots(name);
  }
};
