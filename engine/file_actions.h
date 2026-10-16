#pragma once

#include <functional>
#include <vector>

#include "transfer.h"

class CE7Zip;

namespace backup {
namespace engine {
using Folders = std::vector<FolderSource*>;
using ArchiveWriter = std::function<BOOL(CE7Zip*, LPCWSTR)>;
bool CopyFiles(Transfer* action, const Folders& sources, const Folders& destinations);
bool DeleteFiles(Transfer* action, const Folders& sources, BOOL remove_folders, BOOL read_only);
bool ArchiveFiles(
    Transfer* action, const Folders& sources, const Folders& destinations, const std::wstring& name, const ArchiveWriter& write);
}  // namespace engine
}  // namespace backup
