#include "../service/stdafx.h"

#include "migration_client.h"

#include <set>
#include <stdexcept>

namespace backup {
namespace client {
namespace {
using Object = picojson::object;
using Array = picojson::array;
using Value = picojson::value;

template <typename T>
const T& As(const Value& value) {
  if (!value.is<T>())
    throw std::invalid_argument("migration value type");
  return value.get<T>();
}

void Fields(const Object& object, std::initializer_list<const char*> fields) {
  if (object.size() != fields.size())
    throw std::invalid_argument("migration manifest fields");
  for (auto field : fields)
    if (!object.count(field))
      throw std::invalid_argument("migration manifest field");
}

std::string Text(const Object& object, const char* key) {
  return As<std::string>(object.at(key));
}

void Owner(const contracts::CallerIdentity& caller, const std::string& owner, bool confirmed) {
  if (!service::MigrationOwner(caller.sid) || !service::MigrationOwner(owner) ||
      (owner != caller.sid && (!caller.elevated_administrator || !confirmed)))
    throw std::invalid_argument("foreign owner requires elevated explicit confirmation");
}

Array Review(const service::LegacyConfiguration& legacy) {
  Array values;
  for (const auto& requirement : legacy.review)
    values.emplace_back(requirement);
  return values;
}
}  // namespace

MigrationDraft PrepareMigration(const std::string& bytes,
                                const std::string& selected_path,
                                const contracts::CallerIdentity& caller,
                                const std::string& epoch,
                                const std::string& owner,
                                bool confirmed) {
  Owner(caller, owner, confirmed);
  if (!contracts::IsStableId(epoch))
    throw std::invalid_argument("migration request epoch");
  service::LegacyConfiguration legacy;
  Value original;
  if (!service::ParseLegacy(bytes, &legacy) || !contracts::ParseDocumentJson(bytes, &original))
    throw std::invalid_argument("legacy input failed whole-collection validation");
  MigrationDraft draft;
  draft.count = legacy.schedules.size();
  const auto digest = service::Sha256(bytes);
  draft.request = {service::NewId(),
                   contracts::Command::import_configuration,
                   {{"epoch", Value(epoch)},
                    {"owner_sid", Value(owner)},
                    {"confirm_owner", Value(confirmed)},
                    {"source_sha256", Value(digest)},
                    {"legacy", original}}};
  Value request;
  if (!contracts::ParseJson(contracts::Serialize(draft.request), &request))
    throw std::invalid_argument("legacy input exceeds online frame limits; use explicit offline staging");
  draft.manifest = {{"schema_version", Value(int64_t{1})},
                    {"actor_sid", Value(caller.sid)},
                    {"administrator", Value(caller.elevated_administrator)},
                    {"owner_sid", Value(owner)},
                    {"source_sha256", Value(digest)},
                    {"selected_path", Value(selected_path)},
                    {"request", request},
                    {"review", Value(Review(legacy))}};
  return draft;
}

MigrationDraft ResumeMigration(const Object& manifest, const std::string& saved_bytes, const contracts::CallerIdentity& caller) {
  Fields(manifest, {"schema_version", "actor_sid", "administrator", "owner_sid", "source_sha256", "selected_path", "request", "review"});
  if (As<int64_t>(manifest.at("schema_version")) != 1 || Text(manifest, "actor_sid") != caller.sid ||
      As<bool>(manifest.at("administrator")) != caller.elevated_administrator)
    throw std::invalid_argument("migration identity changed");
  MigrationDraft draft;
  if (contracts::ParseRequest(manifest.at("request").serialize(), &draft.request) != contracts::Status::ok ||
      draft.request.command != contracts::Command::import_configuration)
    throw std::invalid_argument("migration request manifest");
  Fields(draft.request.body, {"epoch", "owner_sid", "confirm_owner", "source_sha256", "legacy"});
  const auto owner = Text(manifest, "owner_sid"), digest = Text(manifest, "source_sha256");
  Owner(caller, owner, As<bool>(draft.request.body.at("confirm_owner")));
  Value original;
  service::LegacyConfiguration legacy;
  if (Text(draft.request.body, "owner_sid") != owner || !contracts::IsStableId(Text(draft.request.body, "epoch")) ||
      Text(draft.request.body, "source_sha256") != digest || service::Sha256(saved_bytes) != digest ||
      !contracts::ParseDocumentJson(saved_bytes, &original) || original != draft.request.body.at("legacy") ||
      !service::ParseLegacy(saved_bytes, &legacy) || manifest.at("review") != Value(Review(legacy)))
    throw std::invalid_argument("migration snapshot/hash/request mismatch");
  (void)Text(manifest, "selected_path");  // Informational only; never opened on resume.
  draft.count = legacy.schedules.size();
  draft.manifest = manifest;
  return draft;
}

bool ValidMigrationReply(const contracts::Request& request, const contracts::Response& response, size_t count) {
  try {
    if (response.request_id != request.request_id || request.command != contracts::Command::import_configuration)
      return false;
    if (response.status != contracts::Status::ok)
      return response.body.empty();
    Fields(response.body, {"id", "owner_sid", "source_sha256", "schedule_ids"});
    const auto& ids = As<Array>(response.body.at("schedule_ids"));
    if (ids.size() != count || !contracts::IsStableId(Text(response.body, "id")) ||
        Text(response.body, "owner_sid") != Text(request.body, "owner_sid") ||
        Text(response.body, "source_sha256") != Text(request.body, "source_sha256"))
      return false;
    std::set<std::string> unique;
    for (const auto& id : ids)
      if (!id.is<std::string>() || !contracts::IsStableId(id.get<std::string>()) || !unique.insert(id.get<std::string>()).second)
        return false;
    return true;
  } catch (const std::exception&) {
    return false;
  }
}

std::string LegacyExport(const std::string& snapshot, const contracts::CallerIdentity& caller, const std::string& owner) {
  Value value;
  if (!contracts::ParseDocumentJson(snapshot, &value) || !value.is<Array>())
    throw std::invalid_argument("invalid service export");
  std::vector<domain::OwnedSchedule> schedules;
  for (const auto& item : value.get<Array>()) {
    domain::OwnedSchedule schedule;
    if (!item.is<Object>() || !domain::OwnedSchedule::Load(item.get<Object>(), &schedule))
      throw std::invalid_argument("invalid exported schedule");
    schedules.push_back(std::move(schedule));
  }
  return Value(service::ExportLegacy(caller, owner, schedules)).serialize();
}
}  // namespace client
}  // namespace backup
