#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "ownership.h"

namespace backup {
namespace contracts {
constexpr int64_t kProtocolVersion = 1;
constexpr size_t kMaximumFrame = 1024 * 1024;
constexpr size_t kMaximumDocument = 16 * 1024 * 1024;
enum class Command {
  hello,
  list,
  get,
  create,
  create_for_owner,
  update,
  remove,
  run,
  cancel,
  jobs,
  get_job,
  logs,
  subscribe,
  export_configuration,
  import_configuration
};
enum class Status {
  ok,
  invalid,
  unsupported_version,
  unknown_command,
  not_found,
  conflict,
  busy,
  unavailable,
  request_mismatch,
  request_expired,
  cursor_expired,
  item_too_large
};

struct Request {
  std::string request_id;
  Command command = Command::hello;
  picojson::object body;
};

struct Response {
  std::string request_id;
  Status status = Status::invalid;
  picojson::object body;
};

bool IsMutation(Command command);
const char* CommandName(Command command);
const char* StatusName(Status status);
bool ParseJson(const std::string& bytes, picojson::value* value);
// Bounded local configuration/export documents. Never use this for IPC frames.
bool ParseDocumentJson(const std::string& bytes, picojson::value* value);
Status ParseRequest(const std::string& bytes, Request* request);
bool ParseResponse(const std::string& bytes, Response* response);
std::string Serialize(const Request& request);
std::string Serialize(const Response& response);
std::vector<uint8_t> Frame(const std::string& payload);
bool FrameLength(const uint8_t* header, size_t* length);

// Accept at most one frame; return bytes consumed so coalesced frames remain
// with the caller. No unbounded buffering or allocation precedes length checks.
class FrameDecoder {
 public:

  enum class Result { more, ready, invalid };
  Result Feed(const uint8_t* bytes, size_t count, size_t* consumed);
  std::string Take();

 private:

  std::vector<uint8_t> header_;
  std::string payload_;
  size_t expected_ = 0;
  bool invalid_ = false;
};
}  // namespace contracts
}  // namespace backup
