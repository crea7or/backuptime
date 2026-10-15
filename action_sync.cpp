#include "stdafx.h"

#include "action_sync.h"

#include <algorithm>
#include <cstddef>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <vector>

#include "action_sync_dialog.h"
#include "file_operations.h"
#include "item_root.h"

namespace {
using file_ops::DeleteOpened;
using file_ops::DisjointDirectories;
using file_ops::EnsureDirectory;
using file_ops::FileHandle;
using file_ops::Join;
using file_ops::OrdinaryPath;
using file_ops::PathLess;
using file_ops::ReadIdentity;
using file_ops::ReadOnlyChange;
using file_ops::ResolveGuarded;
using file_ops::SameFile;
using file_ops::Within;
using Checkpoint = ActionSync::Checkpoint;
using Observer = file_ops::Observer;

struct Node {
  BY_HANDLE_FILE_INFORMATION identity;
  bool verified = false;

  bool directory() const {
    return (identity.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
  }
};

using Tree = std::map<std::wstring, Node, PathLess>;
using Paths = std::set<std::wstring, PathLess>;

bool Matches(const Node& expected, const BY_HANDLE_FILE_INFORMATION& actual) {
  return file_ops::SameSnapshot(expected.identity, actual);
}

bool Absent(const std::wstring& path) {
  return GetFileAttributes(path.c_str()) == INVALID_FILE_ATTRIBUTES &&
         (GetLastError() == ERROR_FILE_NOT_FOUND || GetLastError() == ERROR_PATH_NOT_FOUND);
}

bool Protected(const std::wstring& relative, const Paths& exclusions) {
  std::wstring ancestor(relative);
  for (;;) {
    if (exclusions.count(ancestor)) {
      return true;
    }
    const size_t slash = ancestor.rfind(L'\\');
    if (slash == std::wstring::npos) {
      break;
    }
    ancestor.resize(slash);
  }
  return false;
}

bool ContainsExcluded(const std::wstring& directory, const Paths& exclusions) {
  const auto found = exclusions.lower_bound(Join(directory, L""));
  return found != exclusions.end() && Within(*found, directory);
}

bool Scan(const std::wstring& root,
          FilesFolder* settings,
          ItemRoot* guards,
          Tree* tree,
          Paths* exclusions,
          ActionSync::ScanStatistics* statistics,
          const Observer& observe,
          bool verify = false) {
  size_t verified = 0;
  std::vector<std::wstring> pending(1, L"");
  while (!pending.empty()) {
    if (file_ops::Cancelled())
      return false;
    const std::wstring relative = pending.back();
    pending.pop_back();
    const std::wstring path = relative.empty() ? root : Join(root, relative);
    if (!guards->LockDirectory(path.c_str())) {
      return file_ops::Fail(L"sync_scan_guard", path);
    }
    WIN32_FIND_DATA data = {};
    const HANDLE find = file_ops::FindFirst(Join(path, L"*").c_str(), &data);
    if (find == INVALID_HANDLE_VALUE) {
      if (GetLastError() == ERROR_FILE_NOT_FOUND) {
        continue;
      }
      return file_ops::Fail(L"sync_scan_enumeration", path);
    }

    struct FindCloser {
      HANDLE handle;

      ~FindCloser() {
        FindClose(handle);
      }
    } closer = {find};

    do {
      if (file_ops::Cancelled())
        return false;
      if (CEFile::IsDots(data.cFileName)) {
        continue;
      }
      const std::wstring name(data.cFileName);
      if (name.back() == L'.' || name.back() == L' ') {
        return false;
      }
      const std::wstring key = relative.empty() ? name : Join(relative, name);
      if (Join(root, key).size() >= MAX_PATH) {
        return false;
      }
      const bool directory = (data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0;
      const bool match = (!directory || settings->GetFilters()->GetFlags()->GetFlag(enFILTERS_FOLDERS))
                             ? settings->GetFilters()->CheckThePath(&data) != FALSE
                             : true;
      if (!match || (directory && !settings->GetSubFolders())) {
        exclusions->insert(key);
        continue;
      }
      // Never follow a managed link, including file links and mount points. An
      // excluded link stays outside the mirror scope with its target untouched.
      if (data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) {
        return false;
      }
      BY_HANDLE_FILE_INFORMATION identity = {};
      observe(Checkpoint::scan_entry, Join(root, key));
      if (file_ops::Cancelled())
        return false;
      ++statistics->metadata_reads;
      if (!ReadIdentity(Join(root, key), &identity))
        return file_ops::Fail(L"sync_scan_identity", Join(root, key));
      if (data.dwFileAttributes != identity.dwFileAttributes)
        return file_ops::Fail(L"sync_scan_attributes", Join(root, key), ERROR_FILE_INVALID);
      if (!directory && (data.nFileSizeHigh != identity.nFileSizeHigh || data.nFileSizeLow != identity.nFileSizeLow))
        return file_ops::Fail(L"sync_scan_size", Join(root, key), ERROR_FILE_INVALID);
      if (!directory && CompareFileTime(&data.ftLastWriteTime, &identity.ftLastWriteTime) != 0)
        return file_ops::Fail(L"sync_scan_time", Join(root, key), ERROR_FILE_INVALID);
      if (verify) {
        const auto found = tree->find(key);
        if (found == tree->end() || found->second.verified || !Matches(found->second, identity) || found->first != key) {
          return file_ops::Fail(L"sync_verify_snapshot", Join(root, key), ERROR_FILE_INVALID);
        }
        found->second.verified = true;
        ++verified;
        ++statistics->verified_records;
      } else {
        Node node;
        node.identity = identity;
        if (!tree->emplace(key, node).second) {
          return false;
        }
        ++statistics->retained_records;
      }
      if (directory) {
        pending.push_back(key);
      }
    } while (FindNextFile(find, &data));
    if (GetLastError() != ERROR_NO_MORE_FILES) {
      return file_ops::Fail(L"sync_scan_next", path);
    }
  }
  return !verify || verified == tree->size() || file_ops::Fail(L"sync_verify_count", root, ERROR_FILE_INVALID);
}

bool Synchronize(ActionSync* action,
                 FilesFolder* settings,
                 const std::wstring& source,
                 const std::wstring& target,
                 const Observer& observe,
                 ActionSync::ScanStatistics* statistics) {
  statistics->record_bytes = sizeof(Node);
  ItemRoot source_guards, target_guards;
  const DWORD attributes = GetFileAttributes(source.c_str());
  std::wstring source_name, target_name;
  if (attributes == INVALID_FILE_ATTRIBUTES || !(attributes & FILE_ATTRIBUTE_DIRECTORY) ||
      !ResolveGuarded(source, &source_guards, &source_name) || !ResolveGuarded(target, &target_guards, &target_name) ||
      !DisjointDirectories(source, target) || Within(source_name, target_name) || Within(target_name, source_name)) {
    return false;
  }
  Tree sources, targets;
  Paths excluded_sources, excluded_targets;
  if (!Scan(source, settings, &source_guards, &sources, &excluded_sources, statistics, observe)) {
    return false;
  }
  const DWORD target_attributes = GetFileAttributes(target.c_str());
  if (target_attributes != INVALID_FILE_ATTRIBUTES) {
    if (!Scan(target, settings, &target_guards, &targets, &excluded_targets, statistics, observe)) {
      return false;
    }
  } else if (GetLastError() != ERROR_FILE_NOT_FOUND && GetLastError() != ERROR_PATH_NOT_FOUND) {
    return false;
  }
  for (const auto& node : sources) {
    const auto existing = targets.find(node.first);
    if (Protected(node.first, excluded_targets) || (existing != targets.end() && existing->second.directory() != node.second.directory())) {
      return false;
    }
  }
  if (!EnsureDirectory(target, &target_guards)) {
    return false;
  }
  for (const auto& node : sources) {
    const std::wstring destination = Join(target, node.first);
    if (node.second.directory()) {
      if (!EnsureDirectory(destination, &target_guards)) {
        return false;
      }
    } else if (!file_ops::CopyRegular(Join(source, node.first),
                                      destination,
                                      &node.second.identity,
                                      !action->DoFullBackup(),
                                      action->GetReplaceReadOnly(),
                                      &target_guards,
                                      observe,
                                      false,
                                      action->GetVerifyContents() != FALSE,
                                      action->GetAllowDecryptedDestination() != FALSE)) {
      // A publication failure can include lost parent guards after commit.
      // Stop immediately instead of copying another file with incomplete guards.
      return false;
    }
  }
  // Incomplete copies must not cause destructive pruning of the old target.
  if (!action->GetDeleteExtra()) {
    return true;
  }
  std::vector<Tree::const_reverse_iterator> candidates;
  for (auto node = targets.crbegin(); node != targets.crend(); ++node) {
    if (!sources.count(node->first) && !Protected(node->first, excluded_sources) && !ContainsExcluded(node->first, excluded_sources) &&
        !ContainsExcluded(node->first, excluded_targets)) {
      candidates.push_back(node);
    }
  }
  observe(Checkpoint::before_prune, target);
  Paths current_exclusions;
  // Verify even when no target-only names exist: copying must never publish a
  // successful mirror of a source which changed during that same operation.
  if (!DisjointDirectories(source, target) ||
      !Scan(source, settings, &source_guards, &sources, &current_exclusions, statistics, observe, true) ||
      excluded_sources != current_exclusions) {
    return false;
  }
  for (const auto& node : candidates) {
    if (file_ops::Cancelled())
      return false;
    const std::wstring path = Join(target, node->first);
    observe(Checkpoint::before_delete, path);
    if (file_ops::Cancelled())
      return false;
    // Never prune a name which now has a source counterpart. The rescan above
    // also catches broader changes before the first destructive operation.
    const std::wstring counterpart = Join(source, node->first);
    if (!Absent(counterpart)) {
      return false;
    }
    if (node->second.directory()) {
      target_guards.UnlockDirectory(path.c_str());
      observe(Checkpoint::directory_unlocked, path);
      FileHandle directory(CreateFile(path.c_str(),
                                      DELETE | FILE_LIST_DIRECTORY | FILE_READ_ATTRIBUTES,
                                      FILE_SHARE_READ,
                                      nullptr,
                                      OPEN_EXISTING,
                                      FILE_FLAG_BACKUP_SEMANTICS | FILE_FLAG_OPEN_REPARSE_POINT,
                                      nullptr));
      BY_HANDLE_FILE_INFORMATION identity = {};
      if (directory.get() == INVALID_HANDLE_VALUE || !GetFileInformationByHandle(directory.get(), &identity))
        return file_ops::Fail(L"sync_prune_directory_open", path);
      if (!Matches(node->second, identity))
        return file_ops::Fail(L"sync_prune_directory_snapshot", path, ERROR_FILE_INVALID);
      if (!Absent(counterpart))
        return file_ops::Fail(L"sync_prune_counterpart", counterpart, ERROR_FILE_EXISTS);
      if (file_ops::Cancelled() || !DeleteOpened(directory.get()))
        return file_ops::Fail(L"sync_prune_directory_delete", path);
    } else {
      FileHandle file(
          CreateFile(path.c_str(),
                     DELETE | FILE_READ_DATA | FILE_READ_ATTRIBUTES | (action->GetReplaceReadOnly() ? FILE_WRITE_ATTRIBUTES : 0),
                     FILE_SHARE_READ,
                     nullptr,
                     OPEN_EXISTING,
                     FILE_FLAG_OPEN_REPARSE_POINT,
                     nullptr));
      ReadOnlyChange change(file.get());
      observe(Checkpoint::target_opened, path);
      BY_HANDLE_FILE_INFORMATION identity = {};
      if (file.get() == INVALID_HANDLE_VALUE || !GetFileInformationByHandle(file.get(), &identity))
        return file_ops::Fail(L"sync_prune_file_open", path);
      if (!Matches(node->second, identity))
        return file_ops::Fail(L"sync_prune_file_snapshot", path, ERROR_FILE_INVALID);
      if (!Absent(counterpart))
        return file_ops::Fail(L"sync_prune_counterpart", counterpart, ERROR_FILE_EXISTS);
      if (!change.Allow(action->GetReplaceReadOnly()))
        return file_ops::Fail(L"sync_prune_readonly", path);
      if (file_ops::Cancelled() || !DeleteOpened(file.get()))
        return file_ops::Fail(L"sync_prune_file_delete", path);
      change.Commit();
    }
  }
  return true;
}
}  // namespace

ActionSync::ActionSync() {
  type = TYPE_ACTION_SYNC;
  Core()->GetLanguage()->GetString(0x80, 0x33, &alias);
  Core()->GetLanguage()->GetString(0x80, 0x34, &description);
  itemName = alias;
  SetOptionOnlyNewAndModified(TRUE);
}

ActionSync::ActionSync(const ActionSync& other) : ActionSync() {
  *this = other;
}

bool ActionSync::HasSingleFolderPair() const {
  return m_ceSourceFolders.GetEntriesCount() == 1 && m_ceDestinationFolders.GetEntriesCount() == 1 &&
         dynamic_cast<const FilesFolder*>(m_ceSourceFolders.GetEntry(0)) &&
         dynamic_cast<const FilesFolder*>(m_ceDestinationFolders.GetEntry(0));
}

LPENTRY ActionSync::GetNewCopy() {
  return new ActionSync(*this);
}

bool ActionSync::Save(picojson::object& object) {
  if (!HasSingleFolderPair() || !ActionCopy::Save(object)) {
    return false;
  }
  object["sync_delete_extra"] = picojson::value(delete_extra_ != FALSE);
  object["sync_replace_read_only"] = picojson::value(replace_read_only_ != FALSE);
  return true;
}

bool ActionSync::Load(picojson::object& object) {
  ActionSync loaded;
  if (!picojson::ValidateEntryFields(object) || !loaded.ActionCopy::Load(object) || !loaded.HasSingleFolderPair()) {
    return false;
  }
  loaded.delete_extra_ = picojson::getBool(object, "sync_delete_extra", true);
  loaded.replace_read_only_ = picojson::getBool(object, "sync_replace_read_only", false);
  *this = loaded;
  return true;
}

BOOL ActionSync::StartAction(const Job* job) {
  file_ops::Operation operation(job);
  if (!operation)
    return FALSE;
  FILETIME started;
  GetSystemTimeAsFileTime(&started);
  CalculateFullBackup(&started);
  std::wstring source, target;
  bool success = false;
  statistics_ = ScanStatistics();
  if (HasSingleFolderPair()) {
    FilesFolder* settings = dynamic_cast<FilesFolder*>(GetSourceFolders()->GetEntry(0));
    FilesFolder* destination = dynamic_cast<FilesFolder*>(GetDestinationFolders()->GetEntry(0));
    if (settings && destination && OrdinaryPath(settings->GetAlias(), &source) && OrdinaryPath(destination->GetAlias(), &target)) {
      success = Synchronize(
          this,
          settings,
          source,
          target,
          [this](Checkpoint point, const std::wstring& path) {
            OnCheckpoint(point, path);
          },
          &statistics_);
    }
  }
  success = success && !file_ops::Cancelled();
  CString format, message;
  Core()->GetLanguage()->GetString(0x40, success ? 0x11 : 0x10, &format);
  message.Format(format.GetString(), source.c_str(), target.c_str());
  Core()->GetMessages()->AddMessage(message, success ? MICON_DONE : MICON_ERROR);
  if (success) {
    UpdateValues(&started);
  }
  return success ? TRUE : FALSE;
}

BOOL ActionSync::Edit(DWORD) {
  const ProgressBinding progress = CaptureProgress();
  ActionSync draft(*this);
  if (RunEditor(&draft) != IDOK || !draft.HasSingleFolderPair()) {
    return FALSE;
  }
  *this = draft;
  RestoreProgress(progress);
  return TRUE;
}

INT_PTR ActionSync::RunEditor(ActionSync* draft) {
  ActionSyncDialog dialog(draft);
  return dialog.DoModal();
}
