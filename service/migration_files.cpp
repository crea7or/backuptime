#include "stdafx.h"

#include "migration_files.h"

#include <aclapi.h>
#include <sddl.h>
#include <shlobj.h>

#include <algorithm>
#include <iomanip>
#include <sstream>
#include <stdexcept>

#include "windows_host.h"
#include "windows_identity.h"

namespace backup {
namespace service {
namespace {
using Object = picojson::object;
using Array = picojson::array;
using Value = picojson::value;

[[noreturn]] void Error(const wchar_t* stage, const std::wstring& path, DWORD error = GetLastError()) {
  file_ops::Fail(stage, path, error);
  throw std::runtime_error("migration file operation failed");
}

bool Regular(HANDLE handle) {
  BY_HANDLE_FILE_INFORMATION info = {};
  return GetFileInformationByHandle(handle, &info) && info.nNumberOfLinks == 1 &&
         !(info.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT));
}

void GuardParent(const std::wstring& path, ItemRoot* guards) {
  std::wstring parent, canonical;
  if (!file_ops::Parent(path, &parent) || !file_ops::ResolveGuarded(parent, guards, &canonical))
    Error(L"migration_parent", path);
}

std::string OrdinalId(const std::string& prefix, size_t index) {
  std::ostringstream text;
  text << prefix.substr(0, 24) << std::hex << std::setw(12) << std::setfill('0') << index;
  return text.str();
}

Array ReviewValues(const LegacyConfiguration& legacy) {
  Array review;
  for (const auto& item : legacy.review)
    review.emplace_back(item);
  return review;
}

void PrivateDirectory(const std::wstring& path) {
  const auto caller = MigrationCaller();
  file_ops::FileHandle directory(CreateFileW(path.c_str(),
                                             READ_CONTROL | FILE_READ_ATTRIBUTES,
                                             FILE_SHARE_READ | FILE_SHARE_WRITE,
                                             nullptr,
                                             OPEN_EXISTING,
                                             FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT,
                                             nullptr));
  BY_HANDLE_FILE_INFORMATION info = {};
  PSECURITY_DESCRIPTOR descriptor = nullptr;
  const auto error = GetSecurityInfo(directory.get(),
                                     SE_FILE_OBJECT,
                                     OWNER_SECURITY_INFORMATION | DACL_SECURITY_INFORMATION,
                                     nullptr,
                                     nullptr,
                                     nullptr,
                                     nullptr,
                                     &descriptor);
  std::shared_ptr<void> security(descriptor, LocalFree);
  const std::set<std::string> trusted{"S-1-5-18", "S-1-5-32-544", caller.sid};
  SECURITY_DESCRIPTOR_CONTROL control = 0;
  DWORD revision = 0;
  PACL acl = nullptr;
  BOOL present = FALSE, defaulted = FALSE;
  if (error != ERROR_SUCCESS || !GetFileInformationByHandle(directory.get(), &info) ||
      !(info.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) || (info.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) ||
      !GetSecurityDescriptorControl(descriptor, &control, &revision) || !(control & SE_DACL_PROTECTED) ||
      !TrustedDescriptor(descriptor, true, trusted) || !GetSecurityDescriptorDacl(descriptor, &present, &acl, &defaulted) || !present ||
      !acl)
    Error(L"migration_private_directory", path, ERROR_ACCESS_DENIED);
  for (DWORD index = 0; index < acl->AceCount; ++index) {
    void* raw = nullptr;
    if (!GetAce(acl, index, &raw) || static_cast<ACE_HEADER*>(raw)->AceType != ACCESS_ALLOWED_ACE_TYPE)
      Error(L"migration_private_acl", path, ERROR_ACCESS_DENIED);
    const auto* ace = static_cast<ACCESS_ALLOWED_ACE*>(raw);
    LPSTR sid = nullptr;
    if (!ConvertSidToStringSidA(const_cast<DWORD*>(&ace->SidStart), &sid))
      Error(L"migration_private_sid", path);
    const bool valid = trusted.count(sid) != 0;
    LocalFree(sid);
    if (!valid)
      Error(L"migration_private_reader", path, ERROR_ACCESS_DENIED);
  }
}
}  // namespace

std::unique_ptr<ExecutionOwner> ExecutionOwner::Acquire(const std::wstring& root) {
  auto gate = std::unique_ptr<ExecutionOwner>(new ExecutionOwner);
  std::wstring canonical;
  const auto path = file_ops::Join(root, kExecutionOwnerFile);
  const auto failure = [&](const wchar_t* stage, DWORD error) {
    gate.reset();
    file_ops::Fail(stage, path, error);
    return std::unique_ptr<ExecutionOwner>();
  };
  if (!file_ops::ResolveGuarded(root, &gate->guards_, &canonical))
    return failure(L"execution_owner_parent", GetLastError());
  HANDLE file = CreateFileW(path.c_str(), GENERIC_READ | GENERIC_WRITE, 0, nullptr, OPEN_ALWAYS, FILE_FLAG_OPEN_REPARSE_POINT, nullptr);
  if (file == INVALID_HANDLE_VALUE)
    return failure(L"execution_owner_open", GetLastError());
  gate->file_ = std::make_unique<file_ops::FileHandle>(file);
  if (!Regular(file))
    return failure(L"execution_owner_identity", ERROR_INVALID_DATA);
  return gate;
}

contracts::CallerIdentity MigrationCaller() {
  HANDLE thread = nullptr;
  if (OpenThreadToken(GetCurrentThread(), TOKEN_QUERY, TRUE, &thread)) {
    CloseHandle(thread);
    throw std::runtime_error("migration refuses impersonation");
  }
  if (GetLastError() != ERROR_NO_TOKEN)
    throw std::runtime_error("migration thread identity");
  HANDLE raw = nullptr;
  if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &raw))
    throw std::runtime_error("migration primary identity");
  std::shared_ptr<void> token(raw, CloseHandle);
  contracts::CallerIdentity caller;
  DWORD error = 0;
  if (!ReadTokenIdentity(raw, &caller, &error) || !MigrationOwner(caller.sid))
    throw std::runtime_error("migration owner identity");
  return caller;
}

std::wstring ServiceDataRoot() {
  PWSTR raw = nullptr;
  if (FAILED(SHGetKnownFolderPath(FOLDERID_ProgramData, KF_FLAG_DONT_VERIFY, nullptr, &raw)))
    throw std::runtime_error("service data location");
  const std::wstring path = std::wstring(raw) + L"\\CEZEO software\\BackUpTime";
  CoTaskMemFree(raw);
  return path;
}

std::string ReadMigrationFile(const std::wstring& path, size_t maximum) {
  ItemRoot guards;
  GuardParent(path, &guards);
  file_ops::FileHandle file(
      CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
  if (file.get() == INVALID_HANDLE_VALUE)
    Error(L"migration_read_open", path);
  LARGE_INTEGER size = {};
  if (!Regular(file.get()) || !GetFileSizeEx(file.get(), &size) || size.QuadPart < 0 || static_cast<uint64_t>(size.QuadPart) > maximum ||
      maximum > 64 * 1024 * 1024)
    Error(L"migration_read_identity_size", path, ERROR_INVALID_DATA);
  std::string bytes(static_cast<size_t>(size.QuadPart), '\0');
  DWORD read = 0;
  if (!bytes.empty() && (!ReadFile(file.get(), bytes.data(), static_cast<DWORD>(bytes.size()), &read, nullptr) || read != bytes.size()))
    Error(L"migration_read", path);
  return bytes;
}

void WriteMigrationFile(const std::wstring& path, const std::string& bytes) {
  if (bytes.size() > 64 * 1024 * 1024)
    Error(L"migration_write_size", path, ERROR_FILE_TOO_LARGE);
  ItemRoot guards;
  GuardParent(path, &guards);
  std::wstring parent;
  if (!file_ops::Parent(path, &parent))
    Error(L"migration_write_parent", path);
  PrivateDirectory(parent);
  // Snapshot names are immutable. A partial file is retained as crash evidence;
  // only a complete, flushed manifest makes a bundle eligible for import.
  file_ops::FileHandle file(CreateFileW(path.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, FILE_FLAG_OPEN_REPARSE_POINT, nullptr));
  if (file.get() == INVALID_HANDLE_VALUE)
    Error(L"migration_write_open", path);
  if (!Regular(file.get()))
    Error(L"migration_write_identity", path, ERROR_INVALID_DATA);
  size_t offset = 0;
  while (offset < bytes.size()) {
    DWORD written = 0;
    const DWORD remaining = static_cast<DWORD>(bytes.size() - offset);
    if (!WriteFile(file.get(), bytes.data() + offset, remaining, &written, nullptr) || !written || written > remaining)
      Error(L"migration_write", path);
    offset += written;
  }
  const bool flushed = FlushFileBuffers(file.get()) != FALSE;
  const DWORD flush_error = GetLastError();
  const bool closed = CloseHandle(file.release()) != FALSE;
  if (!flushed || !closed)
    Error(L"migration_flush_close", path, flushed ? GetLastError() : flush_error);
}

std::wstring PrivateMigrationDirectory(const std::wstring& parent, const std::string& id) {
  if (!contracts::IsStableId(id))
    throw std::invalid_argument("migration directory ID");
  const auto caller = MigrationCaller();
  const auto path = file_ops::Join(parent, Wide(id));
  ItemRoot guards;
  if (!file_ops::EnsureDirectory(parent, &guards))
    Error(L"migration_directory_parent", parent);
  const auto sddl = "O:" + caller.sid + "D:P(A;OICI;FA;;;SY)(A;OICI;FA;;;BA)(A;OICI;FA;;;" + caller.sid + ")";
  PSECURITY_DESCRIPTOR descriptor = nullptr;
  if (!ConvertStringSecurityDescriptorToSecurityDescriptorA(sddl.c_str(), SDDL_REVISION_1, &descriptor, nullptr))
    Error(L"migration_directory_security", path);
  std::shared_ptr<void> security(descriptor, LocalFree);
  SECURITY_ATTRIBUTES attributes{sizeof(attributes), descriptor, FALSE};
  if (!CreateDirectoryW(path.c_str(), &attributes))
    Error(L"migration_directory_create", path);
  PrivateDirectory(path);
  return path;
}

void PinMigrationDirectory(const std::wstring& path, ItemRoot* guards) {
  std::wstring canonical;
  if (!guards || !file_ops::ResolveGuarded(path, guards, &canonical))
    Error(L"migration_snapshot_guard", path);
  PrivateDirectory(path);
}

MigrationResult StageLegacySources(const std::wstring& root,
                                   const std::vector<MigrationSource>& sources,
                                   const contracts::CallerIdentity& caller,
                                   const std::string& deployment_id,
                                   file_ops::Observer observer) {
  MigrationResult result;
  if (!caller.elevated_administrator || !MigrationOwner(caller.sid) || !contracts::IsStableId(deployment_id) || sources.empty() ||
      sources.size() > 1024)
    throw std::invalid_argument("offline migration authorization");
  auto gate = ExecutionOwner::Acquire(root);
  if (!gate)
    return result;
  CoordinatorStore store(root, std::move(observer));
  CoordinatorState previous;
  if (!store.Open(&previous) || !previous.pending.empty() || previous.sequence >= INT64_MAX ||
      std::any_of(previous.jobs.begin(), previous.jobs.end(), [](const auto& item) {
        return item.second.status == JobStatus::accepted;
      }))
    return result;
  std::vector<std::string> bytes;
  std::vector<LegacyConfiguration> inputs;
  Array manifest_sources;
  size_t source_bytes = 0;
  std::set<std::string> owners;
  for (size_t index = 0; index < sources.size(); ++index) {
    const auto& source = sources[index];
    if (!owners.insert(source.owner_sid).second)
      throw std::invalid_argument("select one legacy collection per owner");
    bytes.push_back(ReadMigrationFile(source.path));
    if (bytes.back().size() > contracts::kMaximumDocument - source_bytes)
      throw std::invalid_argument("aggregate migration source limit");
    source_bytes += bytes.back().size();
    LegacyConfiguration legacy;
    if (!MigrationOwner(source.owner_sid) || (source.owner_sid != caller.sid && !source.confirmed) || !ParseLegacy(bytes.back(), &legacy))
      throw std::invalid_argument("offline legacy owner or configuration");
    manifest_sources.emplace_back(Object{{"owner_sid", Value(source.owner_sid)},
                                         {"source_sha256", Value(Sha256(bytes.back()))},
                                         {"source_file", Value("source-" + std::to_string(index) + ".json")},
                                         {"review", Value(ReviewValues(legacy))}});
    inputs.push_back(std::move(legacy));
  }
  const auto digest = Sha256(Value(manifest_sources).serialize());
  size_t existing = 0;
  for (size_t index = 0; index < sources.size(); ++index) {
    const auto id = OrdinalId(deployment_id, index);
    for (const auto& receipt : previous.receipts)
      if (receipt.actor_sid == caller.sid && receipt.key.request_id == id) {
        if (receipt.command != contracts::Command::import_configuration || receipt.key.digest != digest ||
            receipt.owner_sid != sources[index].owner_sid || receipt.status != contracts::Status::ok)
          throw std::invalid_argument("offline migration request mismatch");
        ++existing;
      }
  }
  result.directory = file_ops::Join(file_ops::Join(root, L"migration"), Wide(deployment_id));
  ItemRoot snapshots;
  if (existing) {
    if (existing != sources.size())
      throw std::invalid_argument("incomplete offline migration receipts");
    PinMigrationDirectory(result.directory, &snapshots);
    Value saved;
    if (!contracts::ParseDocumentJson(ReadMigrationFile(file_ops::Join(result.directory, L"manifest.json")), &saved) || !saved.is<Object>())
      throw std::invalid_argument("offline migration manifest");
    const auto& manifest = saved.get<Object>();
    if (manifest.size() != 6 || !manifest.at("schema_version").is<int64_t>() || manifest.at("schema_version").get<int64_t>() != 1 ||
        manifest.at("deployment_id") != Value(deployment_id) || manifest.at("actor_sid") != Value(caller.sid) ||
        manifest.at("digest") != Value(digest) || manifest.at("sources") != Value(manifest_sources) ||
        manifest.at("previous_state_sha256") != Value(Sha256(ReadMigrationFile(file_ops::Join(result.directory, L"previous_state.json")))))
      throw std::invalid_argument("offline migration manifest mismatch");
    for (size_t index = 0; index < bytes.size(); ++index)
      if (ReadMigrationFile(file_ops::Join(result.directory, L"source-" + std::to_wstring(index) + L".json")) != bytes[index])
        throw std::invalid_argument("committed migration source snapshot mismatch");
    result.success = result.committed = true;
    return result;
  }
  if (previous.receipts.size() + sources.size() > kMaximumReceipts)
    throw std::invalid_argument("offline migration receipt capacity");
  auto candidate = previous;
  for (size_t index = 0; index < sources.size(); ++index) {
    Array ids;
    if (AppendLegacy(caller, sources[index].owner_sid, sources[index].confirmed, inputs[index], &candidate, &ids) != contracts::Status::ok)
      throw std::invalid_argument("offline migration candidate");
    MutationReceipt receipt;
    receipt.key = {OrdinalId(deployment_id, index), candidate.request_epoch, digest};
    receipt.actor_sid = caller.sid;
    receipt.owner_sid = sources[index].owner_sid;
    receipt.administrator = true;
    receipt.command = contracts::Command::import_configuration;
    receipt.subject_id = NewId();
    receipt.reply = {{"id", Value(receipt.subject_id)},
                     {"owner_sid", Value(receipt.owner_sid)},
                     {"source_sha256", Value(Sha256(bytes[index]))},
                     {"schedule_ids", Value(ids)}};
    AppendChanges(&candidate, previous, &receipt, -1);
    candidate.receipts.push_back(std::move(receipt));
  }
  candidate.sequence = previous.sequence + 1;
  std::string checked;
  CoordinatorState decoded;
  if (!SaveState(candidate, &checked) || checked.size() > contracts::kMaximumDocument || !LoadState(checked, &decoded))
    throw std::invalid_argument("offline migration state validation");
  const auto state_path = file_ops::Join(file_ops::Join(root, L"state"), L"coordinator.json");
  std::string before;
  if (GetFileAttributesW(state_path.c_str()) != INVALID_FILE_ATTRIBUTES)
    before = ReadMigrationFile(state_path);
  else if (GetLastError() != ERROR_FILE_NOT_FOUND)
    Error(L"migration_previous_state", state_path);
  const Object manifest{{"schema_version", Value(int64_t{1})},
                        {"deployment_id", Value(deployment_id)},
                        {"actor_sid", Value(caller.sid)},
                        {"digest", Value(digest)},
                        {"previous_state_sha256", Value(Sha256(before))},
                        {"sources", Value(manifest_sources)}};
  const auto manifest_bytes = Value(manifest).serialize();
  if (GetFileAttributesW(result.directory.c_str()) == INVALID_FILE_ATTRIBUTES) {
    if (GetLastError() != ERROR_FILE_NOT_FOUND && GetLastError() != ERROR_PATH_NOT_FOUND)
      Error(L"migration_snapshot_status", result.directory);
    PrivateMigrationDirectory(file_ops::Join(root, L"migration"), deployment_id);
    PinMigrationDirectory(result.directory, &snapshots);
    for (size_t index = 0; index < bytes.size(); ++index)
      WriteMigrationFile(file_ops::Join(result.directory, L"source-" + std::to_wstring(index) + L".json"), bytes[index]);
    WriteMigrationFile(file_ops::Join(result.directory, L"previous_state.json"), before);
    WriteMigrationFile(file_ops::Join(result.directory, L"manifest.json"), manifest_bytes);
  } else {
    PinMigrationDirectory(result.directory, &snapshots);
    if (ReadMigrationFile(file_ops::Join(result.directory, L"manifest.json")) != manifest_bytes ||
        ReadMigrationFile(file_ops::Join(result.directory, L"previous_state.json")) != before)
      throw std::invalid_argument("offline migration snapshot mismatch");
    for (size_t index = 0; index < bytes.size(); ++index)
      if (ReadMigrationFile(file_ops::Join(result.directory, L"source-" + std::to_wstring(index) + L".json")) != bytes[index])
        throw std::invalid_argument("offline migration source snapshot mismatch");
  }
  const auto committed = store.Commit(candidate);
  result.success = committed.success;
  result.committed = committed.committed;
  return result;
}
}  // namespace service
}  // namespace backup
