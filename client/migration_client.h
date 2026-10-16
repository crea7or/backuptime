#pragma once

#include "../service/migration.h"

namespace backup {
namespace client {
struct MigrationDraft {
  contracts::Request request;
  picojson::object manifest;
  size_t count = 0;
};

MigrationDraft PrepareMigration(const std::string& bytes,
                                const std::string& selected_path,
                                const contracts::CallerIdentity& caller,
                                const std::string& epoch,
                                const std::string& owner,
                                bool confirmed);
MigrationDraft ResumeMigration(const picojson::object& manifest, const std::string& saved_bytes, const contracts::CallerIdentity& caller);
bool ValidMigrationReply(const contracts::Request& request, const contracts::Response& response, size_t count);
std::string LegacyExport(const std::string& snapshot, const contracts::CallerIdentity& caller, const std::string& owner);
}  // namespace client
}  // namespace backup
