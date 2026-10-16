#include "stdafx.h"

#include "ipc.h"

#include <algorithm>
#include <stdexcept>

namespace backup {
namespace contracts {
namespace {
bool Utf8(const std::string& text) {
  for (size_t i = 0; i < text.size();) {
    const auto lead = static_cast<unsigned char>(text[i++]);
    if (!lead)
      return false;
    if (lead < 0x80)
      continue;
    unsigned code = 0, minimum = 0;
    size_t remaining = 0;
    if (lead >= 0xc2 && lead <= 0xdf) {
      code = lead & 31;
      minimum = 0x80;
      remaining = 1;
    } else if (lead >= 0xe0 && lead <= 0xef) {
      code = lead & 15;
      minimum = 0x800;
      remaining = 2;
    } else if (lead >= 0xf0 && lead <= 0xf4) {
      code = lead & 7;
      minimum = 0x10000;
      remaining = 3;
    } else
      return false;
    if (remaining > text.size() - i)
      return false;
    while (remaining--) {
      const auto next = static_cast<unsigned char>(text[i++]);
      if ((next & 0xc0) != 0x80)
        return false;
      code = (code << 6) | (next & 63);
    }
    if (code < minimum || code > 0x10ffff || (code >= 0xd800 && code <= 0xdfff))
      return false;
  }
  return true;
}

class StrictContext : public picojson::default_parse_context {
 public:

  StrictContext(picojson::value* value, size_t* nodes, size_t depth = 0, size_t node_limit = 65536)
      : default_parse_context(value), nodes_(nodes), depth_(depth), node_limit_(node_limit) {
  }

  template <typename Iter>
  bool parse_string(picojson::input<Iter>& input) {
    return default_parse_context::parse_string(input) && out_->get<std::string>().size() <= 256 * 1024 && Utf8(out_->get<std::string>());
  }

  bool parse_array_start() {
    return depth_ < 16 && default_parse_context::parse_array_start();
  }

  bool parse_object_start() {
    return depth_ < 16 && default_parse_context::parse_object_start();
  }

  template <typename Iter>
  bool parse_array_item(picojson::input<Iter>& input, size_t) {
    if (++*nodes_ > node_limit_)
      return false;
    auto& array = out_->get<picojson::array>();
    array.emplace_back();
    StrictContext child(&array.back(), nodes_, depth_ + 1, node_limit_);
    return picojson::_parse(child, input);
  }

  template <typename Iter>
  bool parse_object_item(picojson::input<Iter>& input, const std::string& key) {
    auto& object = out_->get<picojson::object>();
    if (++*nodes_ > node_limit_ || key.size() > 256 || !Utf8(key) || object.count(key))
      return false;
    StrictContext child(&object[key], nodes_, depth_ + 1, node_limit_);
    return picojson::_parse(child, input);
  }

 private:

  size_t* nodes_;
  size_t depth_;
  size_t node_limit_;
};

const char* const commands[] = {"hello",
                                "list",
                                "get",
                                "create",
                                "create_for_owner",
                                "update",
                                "remove",
                                "run",
                                "cancel",
                                "jobs",
                                "get_job",
                                "logs",
                                "subscribe",
                                "export",
                                "import"};
const char* const statuses[] = {"ok",
                                "invalid",
                                "unsupported_version",
                                "unknown_command",
                                "not_found",
                                "conflict",
                                "busy",
                                "unavailable",
                                "request_mismatch",
                                "request_expired",
                                "cursor_expired",
                                "item_too_large"};

bool Envelope(const picojson::value& value, const char* field, const picojson::object** result) {
  if (!value.is<picojson::object>())
    return false;
  const auto& object = value.get<picojson::object>();
  if (object.size() != 4 || !object.count("version") || !object.count("request_id") || !object.count(field) || !object.count("body") ||
      !object.at("version").is<int64_t>() || !object.at("request_id").is<std::string>() || !object.at(field).is<std::string>() ||
      !object.at("body").is<picojson::object>())
    return false;
  *result = &object;
  return true;
}
}  // namespace

bool IsMutation(Command command) {
  return (command >= Command::create && command <= Command::cancel) || command == Command::import_configuration;
}

const char* CommandName(Command command) {
  const auto index = static_cast<size_t>(command);
  return index < std::size(commands) ? commands[index] : "invalid";
}

const char* StatusName(Status status) {
  const auto index = static_cast<size_t>(status);
  return index < std::size(statuses) ? statuses[index] : "invalid";
}

namespace {
bool ParseLimited(const std::string& bytes, picojson::value* value, size_t maximum, size_t node_limit) {
  if (!value || bytes.empty() || bytes.size() > maximum || !Utf8(bytes))
    return false;
  picojson::value candidate;
  size_t nodes = 0;
  StrictContext context(&candidate, &nodes, 0, node_limit);
  std::string error;
  const auto end = picojson::_parse(context, bytes.begin(), bytes.end(), &error);
  if (!error.empty() || std::any_of(end, bytes.end(), [](char c) {
        return c != ' ' && c != '\t' && c != '\r' && c != '\n';
      }))
    return false;
  *value = std::move(candidate);
  return true;
}
}  // namespace

bool ParseJson(const std::string& bytes, picojson::value* value) {
  return ParseLimited(bytes, value, kMaximumFrame, 65536);
}

bool ParseDocumentJson(const std::string& bytes, picojson::value* value) {
  return ParseLimited(bytes, value, kMaximumDocument, 1024 * 1024);
}

Status ParseRequest(const std::string& bytes, Request* request) {
  picojson::value value;
  const picojson::object* object = nullptr;
  if (!request || !ParseJson(bytes, &value) || !Envelope(value, "command", &object))
    return Status::invalid;
  const auto& id = object->at("request_id").get<std::string>();
  if (!IsStableId(id))
    return Status::invalid;
  request->request_id = id;
  if (object->at("version").get<int64_t>() != kProtocolVersion)
    return Status::unsupported_version;
  const auto& name = object->at("command").get<std::string>();
  for (size_t i = 0; i < std::size(commands); ++i)
    if (name == commands[i]) {
      request->command = static_cast<Command>(i);
      request->body = object->at("body").get<picojson::object>();
      return Status::ok;
    }
  return Status::unknown_command;
}

bool ParseResponse(const std::string& bytes, Response* response) {
  picojson::value value;
  const picojson::object* object = nullptr;
  if (!response || !ParseJson(bytes, &value) || !Envelope(value, "status", &object) ||
      object->at("version").get<int64_t>() != kProtocolVersion)
    return false;
  const auto id = object->at("request_id").get<std::string>();
  if (!id.empty() && !IsStableId(id))
    return false;
  const auto& name = object->at("status").get<std::string>();
  for (size_t i = 0; i < std::size(statuses); ++i)
    if (name == statuses[i]) {
      response->request_id = id;
      response->status = static_cast<Status>(i);
      response->body = object->at("body").get<picojson::object>();
      return true;
    }
  return false;
}

std::string Serialize(const Request& request) {
  return picojson::value(picojson::object{{"version", picojson::value(kProtocolVersion)},
                                          {"request_id", picojson::value(request.request_id)},
                                          {"command", picojson::value(std::string(CommandName(request.command)))},
                                          {"body", picojson::value(request.body)}})
      .serialize();
}

std::string Serialize(const Response& response) {
  return picojson::value(picojson::object{{"version", picojson::value(kProtocolVersion)},
                                          {"request_id", picojson::value(response.request_id)},
                                          {"status", picojson::value(std::string(StatusName(response.status)))},
                                          {"body", picojson::value(response.body)}})
      .serialize();
}

bool FrameLength(const uint8_t* header, size_t* length) {
  if (!header || !length)
    return false;
  const uint32_t value = uint32_t(header[0]) | (uint32_t(header[1]) << 8) | (uint32_t(header[2]) << 16) | (uint32_t(header[3]) << 24);
  if (!value || value > kMaximumFrame)
    return false;
  *length = value;
  return true;
}

std::vector<uint8_t> Frame(const std::string& payload) {
  if (payload.empty() || payload.size() > kMaximumFrame)
    return {};
  std::vector<uint8_t> result(4);
  for (size_t i = 0; i < 4; ++i)
    result[i] = static_cast<uint8_t>(payload.size() >> (8 * i));
  result.insert(result.end(), payload.begin(), payload.end());
  return result;
}

FrameDecoder::Result FrameDecoder::Feed(const uint8_t* bytes, size_t count, size_t* consumed) {
  if (!consumed || (!bytes && count) || invalid_)
    return Result::invalid;
  *consumed = 0;
  while (header_.size() < 4 && *consumed < count)
    header_.push_back(bytes[(*consumed)++]);
  if (header_.size() < 4)
    return Result::more;
  if (!expected_ && !FrameLength(header_.data(), &expected_)) {
    invalid_ = true;
    return Result::invalid;
  }
  const auto size = std::min(count - *consumed, expected_ - payload_.size());
  if (size)
    payload_.append(reinterpret_cast<const char*>(bytes + *consumed), size);
  *consumed += size;
  return payload_.size() == expected_ ? Result::ready : Result::more;
}

std::string FrameDecoder::Take() {
  if (!expected_ || payload_.size() != expected_ || invalid_)
    return {};
  auto result = std::move(payload_);
  header_.clear();
  payload_.clear();
  expected_ = 0;
  return result;
}
}  // namespace contracts
}  // namespace backup
