#pragma once

#include <string>

#include "build_version.h"

namespace backup {
namespace contracts {
inline std::string BuildIdentity() {
  return std::to_string(BUILDCOUNT_VERSION / 100) + "." + std::to_string(BUILDCOUNT_VERSION % 100) + "." + std::to_string(BUILDCOUNT_NUM) +
         "." + std::to_string(BACKUP_DEPLOYMENT_ABI);
}
}  // namespace contracts
}  // namespace backup
