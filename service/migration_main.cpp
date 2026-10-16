#include "stdafx.h"

#include <objbase.h>

#include <iostream>
#include <map>
#include <set>
#include <stdexcept>

#include "../client/migration_client.h"
#include "../contracts/build_identity.h"
#include "migration_files.h"
#include "windows_host.h"

namespace {
namespace ct = backup::contracts;
namespace sv = backup::service;
using Object = picojson::object;
using Array = picojson::array;
using Value = picojson::value;
std::atomic_bool cancelled{false};

BOOL WINAPI Interrupt(DWORD type) {
  if (type != CTRL_C_EVENT && type != CTRL_BREAK_EVENT)
    return FALSE;
  cancelled.store(true);
  return TRUE;
}

template <class T>
const T& As(const Value& value) {
  if (!value.is<T>())
    throw std::invalid_argument("migration value type");
  return value.get<T>();
}

void Keys(const Object& object, std::initializer_list<const char*> fields) {
  if (object.size() != fields.size())
    throw std::invalid_argument("migration fields");
  for (auto field : fields)
    if (!object.count(field))
      throw std::invalid_argument("migration field");
}

std::string Text(const Object& object, const char* key) {
  return As<std::string>(object.at(key));
}

std::wstring Absolute(const std::wstring& path) {
  wchar_t buffer[32768] = {};
  const auto size = GetFullPathNameW(path.c_str(), static_cast<DWORD>(std::size(buffer)), buffer, nullptr);
  if (!size || size >= std::size(buffer))
    throw std::invalid_argument("absolute migration path");
  std::wstring ordinary;
  if (!file_ops::OrdinaryPath(buffer, &ordinary))
    throw std::invalid_argument("ordinary migration path");
  return ordinary;
}

class Connection {
 public:

  Connection() : client_({sv::kServiceName}) {
    const auto local = sv::MigrationCaller();
    const auto hello = Call(ct::Command::hello, {});
    if (Text(hello.body, "build") != ct::BuildIdentity())
      throw std::runtime_error("incompatible service build");
    caller = {Text(hello.body, "owner_sid"), As<bool>(hello.body.at("administrator"))};
    epoch = Text(hello.body, "epoch");
    if (caller.sid != local.sid || caller.elevated_administrator != local.elevated_administrator || !ct::IsStableId(epoch))
      throw std::runtime_error("service identity does not match migration caller");
  }

  ct::Response Call(ct::Command command, Object body) {
    const ct::Request request{sv::NewId(), command, std::move(body)};
    ct::Response response;
    DWORD error = 0;
    if (!client_.Call(sv::kPublicPipe, request, &response, 10000, &cancelled, &error) || response.request_id != request.request_id ||
        response.status != ct::Status::ok)
      throw std::runtime_error("service query failed");
    return response;
  }

  int Import(const ct::Request& request, const std::wstring& directory, size_t schedules) {
    ct::Response response;
    DWORD error = 0;
    if (!client_.Call(sv::kPublicPipe, request, &response, 10000, &cancelled, &error) || response.request_id != request.request_id) {
      std::wcerr << L"Outcome uncertain. Preserve this bundle and explicitly resume: " << directory << L"\\manifest.json\n";
      return 2;
    }
    if (!backup::client::ValidMigrationReply(request, response, schedules))
      throw std::runtime_error("unverified import reply; preserve bundle and reconcile exact request");
    sv::WriteMigrationFile(file_ops::Join(directory, L"result-" + sv::Wide(sv::NewId()) + L".json"), ct::Serialize(response));
    std::cout << "Import result: " << ct::StatusName(response.status) << ". ";
    if (response.status == ct::Status::ok)
      std::cout << schedules
                << " schedules preserved and disabled. Review owner enrollment, paths and action requirements before enabling.\n";
    else
      std::cout << "No automatic resubmission. Inspect service state before starting a new import.\n";
    return response.status == ct::Status::ok ? 0 : 3;
  }

  void Release(const std::string& owner, const std::string& cursor) {
    const ct::Request request{
        sv::NewId(), ct::Command::export_configuration, {{"owner_sid", Value(owner)}, {"cursor", Value(cursor)}, {"release", Value(true)}}};
    ct::Response ignored;
    DWORD error = 0;
    client_.Call(sv::kPublicPipe, request, &ignored, 1000, nullptr, &error);
  }

  std::string Export(const std::string& owner) {
    if (!sv::MigrationOwner(owner) || (owner != caller.sid && !caller.elevated_administrator))
      throw std::invalid_argument("export owner");
    std::string cursor, bytes;
    int64_t offset = 0, total = -1;

    struct Release {
      Connection& connection;
      const std::string& owner;
      std::string& cursor;

      ~Release() {
        if (cursor.empty())
          return;
        try {
          connection.Release(owner, cursor);
        } catch (...) {}
      }
    } release{*this, owner, cursor};

    for (size_t page = 0; page < 4097; ++page) {
      Object body{{"owner_sid", Value(owner)}, {"limit", Value(int64_t{65536})}};
      if (!cursor.empty()) {
        body["cursor"] = Value(cursor);
        body["offset"] = Value(offset);
      }
      const auto response = Call(ct::Command::export_configuration, body);
      const auto token = Text(response.body, "cursor"), chunk = Text(response.body, "chunk");
      const auto next = As<int64_t>(response.body.at("next_offset")), count = As<int64_t>(response.body.at("total_bytes"));
      if (!ct::IsStableId(token) || (!cursor.empty() && token != cursor) || count < 0 ||
          static_cast<uint64_t>(count) > ct::kMaximumDocument || (total >= 0 && count != total) || next < offset || next > count ||
          static_cast<uint64_t>(next - offset) != chunk.size())
        throw std::runtime_error("invalid export page");
      cursor = token;
      total = count;
      bytes += chunk;
      const bool done = As<bool>(response.body.at("done"));
      if (done) {
        if (next != total)
          throw std::runtime_error("incomplete export");
        return bytes;
      }
      if (next == offset)
        throw std::runtime_error("stalled export");
      offset = next;
    }
    throw std::runtime_error("export page ceiling");
  }

  ct::CallerIdentity caller;
  std::string epoch;

 private:

  sv::PipeClient client_;
};

struct Arguments {
  std::wstring mode;
  std::map<std::wstring, std::wstring> values;
  bool confirmed = false;

  explicit Arguments(int count, wchar_t** arguments) {
    const std::set<std::wstring> modes{
        L"--import", L"--resume", L"--export", L"--stage", L"--offline-export", L"--probe", L"--check-store"};
    for (int index = 1; index < count; ++index) {
      const std::wstring key = arguments[index];
      if (key == L"--confirm-owner") {
        if (confirmed)
          throw std::invalid_argument("duplicate owner confirmation");
        confirmed = true;
      } else if (modes.count(key)) {
        if (!mode.empty())
          throw std::invalid_argument("select one migration mode");
        mode = key;
        if (key != L"--export" && key != L"--offline-export" && key != L"--probe" && key != L"--check-store") {
          if (++index == count)
            throw std::invalid_argument("missing migration source");
          values[key] = arguments[index];
        }
      } else if (key == L"--owner" || key == L"--journal" || key == L"--deployment-id") {
        if (++index == count || !values.emplace(key, arguments[index]).second)
          throw std::invalid_argument("missing/duplicate migration option");
      } else
        throw std::invalid_argument("unknown migration option");
    }
    if (mode.empty())
      throw std::invalid_argument("select a migration mode");
    std::set<std::wstring> allowed{mode};
    if (mode == L"--stage")
      allowed.insert(L"--deployment-id");
    else if (mode != L"--resume" && mode != L"--probe" && mode != L"--check-store") {
      allowed.insert(L"--owner");
      allowed.insert(L"--journal");
    }
    for (const auto& value : values)
      if (!allowed.count(value.first))
        throw std::invalid_argument("option does not apply to selected migration mode");
    if (confirmed && (mode == L"--stage" || mode == L"--resume" || mode == L"--probe" || mode == L"--check-store"))
      throw std::invalid_argument("owner confirmation belongs to the preserved request/source manifest");
  }

  std::wstring Required(const wchar_t* name) const {
    const auto found = values.find(name);
    if (found == values.end() || found->second.empty())
      throw std::invalid_argument("missing required migration option");
    return found->second;
  }

  std::string Owner(const ct::CallerIdentity& caller) const {
    const auto found = values.find(L"--owner");
    const auto owner = found == values.end() ? caller.sid : sv::Utf8(found->second);
    if (!sv::MigrationOwner(owner) || (owner != caller.sid && (!caller.elevated_administrator || !confirmed)))
      throw std::invalid_argument("foreign owner requires elevated administrator and --confirm-owner");
    return owner;
  }
};

Object LoadObject(const std::wstring& path) {
  Value value;
  if (!ct::ParseDocumentJson(sv::ReadMigrationFile(path), &value) || !value.is<Object>())
    throw std::invalid_argument("migration JSON document");
  return value.get<Object>();
}

void VerifyMachineRoot(const std::wstring& root) {
  sv::ProtectedPaths pins;
  const auto service = sv::AccountSid(std::wstring(L"NT SERVICE\\") + sv::kServiceName);
  if (!ct::IsOwnerSid(service) || !pins.Pin(root, true, {"S-1-5-18", "S-1-5-32-544", "S-1-5-19", service}))
    throw std::runtime_error("unprotected service data root");
  sv::HostConfig config;
  config.root = root;
  config.broker_sid = "S-1-5-19";
  config.service_sid = service;
  if (!sv::ValidateControlPaths(config))
    throw std::runtime_error("unprotected service control files");
}

int Run(const Arguments& arguments) {
  const auto local = sv::MigrationCaller();
  if (arguments.mode == L"--check-store") {
    if (!local.elevated_administrator)
      throw std::invalid_argument("offline store check requires elevation");
    const auto root = sv::ServiceDataRoot();
    VerifyMachineRoot(root);
    // Installer holds the execution gate. Opening the store is exclusive and
    // read-only: never recover/replay jobs during a deployment check.
    sv::CoordinatorStore store(root);
    sv::CoordinatorState state;
    if (!store.Open(&state) || !state.pending.empty())
      throw std::runtime_error("service store is active, invalid or has queued work");
    for (const auto& job : state.jobs)
      if (job.second.status == sv::JobStatus::accepted)
        throw std::runtime_error("service store has uncertain accepted work");
    std::cout << "Store validated without admission or mutation.\n";
    return 0;
  }
  if (arguments.mode == L"--stage") {
    if (!local.elevated_administrator)
      throw std::invalid_argument("offline staging requires elevation");
    const auto root = sv::ServiceDataRoot();
    VerifyMachineRoot(root);
    const auto document = LoadObject(Absolute(arguments.Required(L"--stage")));
    Keys(document, {"sources"});
    std::vector<sv::MigrationSource> sources;
    for (const auto& item : As<Array>(document.at("sources"))) {
      const auto& source = As<Object>(item);
      Keys(source, {"owner_sid", "path", "confirm_owner"});
      sources.push_back({Absolute(sv::Wide(Text(source, "path"))), Text(source, "owner_sid"), As<bool>(source.at("confirm_owner"))});
    }
    const auto result = sv::StageLegacySources(root, sources, local, sv::Utf8(arguments.Required(L"--deployment-id")));
    std::wcout << L"Preserved offline migration bundle: " << result.directory << L"\n";
    std::cout << "Store publication: " << (result.success ? "ok" : result.committed ? "committed; recovery required" : "failed") << '\n';
    return result.success ? 0 : 2;
  }
  if (arguments.mode == L"--offline-export") {
    if (!local.elevated_administrator)
      throw std::invalid_argument("offline export requires elevation");
    const auto owner = arguments.Owner(local);
    const auto root = sv::ServiceDataRoot();
    VerifyMachineRoot(root);
    auto gate = sv::ExecutionOwner::Acquire(root);
    if (!gate)
      throw std::runtime_error("execution owner is active");
    sv::CoordinatorStore store(root);
    sv::CoordinatorState state;
    if (!store.Open(&state))
      throw std::runtime_error("service store is active or invalid");
    std::vector<backup::domain::OwnedSchedule> owned;
    for (const auto& schedule : state.schedules)
      if (schedule.second.schedule.identity().owner_sid == owner)
        owned.push_back(schedule.second.schedule);
    const auto directory = sv::PrivateMigrationDirectory(Absolute(arguments.Required(L"--journal")));
    ItemRoot bundle_guards;
    sv::PinMigrationDirectory(directory, &bundle_guards);
    const auto bytes = Value(sv::ExportLegacy(local, owner, owned)).serialize();
    sv::WriteMigrationFile(file_ops::Join(directory, L"legacy.json"), bytes);
    sv::WriteMigrationFile(file_ops::Join(directory, L"manifest.json"),
                           Value(Object{{"schema_version", Value(int64_t{1})},
                                        {"actor_sid", Value(local.sid)},
                                        {"owner_sid", Value(owner)},
                                        {"legacy_sha256", Value(sv::Sha256(bytes))}})
                               .serialize());
    std::wcout << L"Owner-scoped rollback export: " << directory << L"\\legacy.json\n";
    return 0;
  }
  Connection connection;
  if (arguments.mode == L"--probe") {
    std::cout << "Compatible authenticated service: " << ct::BuildIdentity() << '\n';
    return 0;
  }
  if (arguments.mode == L"--resume") {
    const auto path = Absolute(arguments.Required(L"--resume"));
    std::wstring directory;
    if (!file_ops::Parent(path, &directory))
      throw std::invalid_argument("migration manifest parent");
    ItemRoot bundle_guards;
    sv::PinMigrationDirectory(directory, &bundle_guards);
    const auto manifest = LoadObject(path);
    const auto bytes = sv::ReadMigrationFile(file_ops::Join(directory, L"source.json"));
    const auto draft = backup::client::ResumeMigration(manifest, bytes, local);
    return connection.Import(draft.request, directory, draft.count);
  }
  const auto owner = arguments.Owner(connection.caller);
  if (arguments.mode == L"--export") {
    const auto bytes = connection.Export(owner);
    const auto legacy = backup::client::LegacyExport(bytes, connection.caller, owner);
    const auto directory = sv::PrivateMigrationDirectory(Absolute(arguments.Required(L"--journal")));
    ItemRoot bundle_guards;
    sv::PinMigrationDirectory(directory, &bundle_guards);
    sv::WriteMigrationFile(file_ops::Join(directory, L"service_snapshot.json"), bytes);
    sv::WriteMigrationFile(file_ops::Join(directory, L"legacy.json"), legacy);
    sv::WriteMigrationFile(file_ops::Join(directory, L"manifest.json"),
                           Value(Object{{"schema_version", Value(int64_t{1})},
                                        {"actor_sid", Value(local.sid)},
                                        {"owner_sid", Value(owner)},
                                        {"snapshot_sha256", Value(sv::Sha256(bytes))},
                                        {"legacy_sha256", Value(sv::Sha256(legacy))}})
                               .serialize());
    std::wcout << L"Owner-scoped export: " << directory << L"\\legacy.json\n";
    return 0;
  }
  const auto selected = Absolute(arguments.Required(L"--import"));
  const auto bytes = sv::ReadMigrationFile(selected);
  const auto draft =
      backup::client::PrepareMigration(bytes, sv::Utf8(selected), connection.caller, connection.epoch, owner, arguments.confirmed);
  const auto directory = sv::PrivateMigrationDirectory(Absolute(arguments.Required(L"--journal")));
  ItemRoot bundle_guards;
  sv::PinMigrationDirectory(directory, &bundle_guards);
  sv::WriteMigrationFile(file_ops::Join(directory, L"source.json"), bytes);
  sv::WriteMigrationFile(file_ops::Join(directory, L"manifest.json"), Value(draft.manifest).serialize());
  std::wcout << L"Preserved import bundle: " << directory << L"\\manifest.json\n";
  return connection.Import(draft.request, directory, draft.count);
}
}  // namespace

int wmain(int argc, wchar_t** argv) {
  try {
    if (argc == 2 && std::wstring(argv[1]) == L"--help") {
      std::cout << "BackUp.Migrate --import file --journal directory [--owner SID --confirm-owner]\n"
                   "BackUp.Migrate --resume bundle/manifest.json\n"
                   "BackUp.Migrate --export --journal directory [--owner SID --confirm-owner]\n"
                   "Elevated deployment only: --stage sources.json --deployment-id UUID\n"
                   "Elevated rollback only: --offline-export --journal directory [--owner SID --confirm-owner]\n"
                   "Deployment checks: --probe or elevated --check-store\n"
                   "Imports remain disabled. Source files and backup payloads are never replaced.\n";
      return 0;
    }
    if (!SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_APPLICATION_DIR | LOAD_LIBRARY_SEARCH_SYSTEM32) ||
        FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED)))
      return 1;

    struct Apartment {
      ~Apartment() {
        CoUninitialize();
      }
    } apartment;

    SetConsoleCtrlHandler(Interrupt, TRUE);
    return Run(Arguments(argc, argv));
  } catch (const std::exception& error) {
    std::cerr << "Migration stopped: " << error.what() << ". No automatic retry.\n";
    const auto diagnostic = file_ops::GetFailureDiagnostic();
    if (diagnostic.stage)
      std::wcerr << diagnostic.stage << L" win32 " << diagnostic.error << L" path " << diagnostic.path << L"\n";
    return 1;
  }
}
