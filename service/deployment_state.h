#pragma once

#include <string>

#include "windows_host.h"

namespace backup {
namespace service {
bool ActiveDeployment(const std::string& bytes);
bool VerifyDeployment(const HostConfig& config, ProtectedPaths* pins);
}  // namespace service
}  // namespace backup
