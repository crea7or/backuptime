// Document modified at : Sunday, May 09, 2010 4:31:25 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

class ItemFolder;
class ItemRoot;

#include "7zip/CE7Zip.h"
#include "engine/transfer.h"

enum ItemType { TYPE_ITEM_NULL = 0, TYPE_ITEM_FILE = 1, TYPE_ITEM_FOLDER = 2, TYPE_ITEM_ROOT = 3 };

class Item {
 public:

  enum COPY_FLAGS { CCF_ONLY_NEW = 0x0001, CCF_IF_SIZE = 0x0002 };

  Item(ItemFolder* parent_item_folder = NULL);
  virtual ~Item();

  void SetFindData(WIN32_FIND_DATA* find_file_data);
  bool CaptureSnapshot(const WIN32_FIND_DATA& expected);

  const BY_HANDLE_FILE_INFORMATION* GetSnapshot() const {
    return snapshot_valid_ ? &snapshot_ : nullptr;
  }

  virtual DWORD64 GetSize() {
    return 0;
  };

  virtual void SetSize(DWORD64){};

  LPCWSTR GetName() {
    return name_.c_str();
  };

  void SetName(LPCWSTR name) {
    name_ = name;
  };

  LPCWSTR GetPath() {
    return path_.c_str();
  };

  void SetPath(LPCWSTR path) {
    path_ = path;
  };

  DWORD GetAttributes() {
    return attributes_;
  };

  void SetAttributes(DWORD attributes) {
    attributes_ = attributes;
  };

  FILETIME GetLastWriteTime() {
    return last_write_time_;
  };

  void SetLastWriteTime(FILETIME last_write_time) {
    last_write_time_ = last_write_time;
  };

  ItemFolder* GetParentFolder() {
    return parent_item_folder_;
  };

  void SetParentFolder(ItemFolder* parent_item_folder) {
    parent_item_folder_ = parent_item_folder;
  };

  ItemType GetType() {
    return type_;
  };

  virtual void GetMostHighSize(DWORD64* size_output) {
    if (GetSize() > *size_output) {
      *size_output = GetSize();
    }
  }

  void GetPath(std::wstring* text_output);
  void GetPathByRoot(std::wstring* text_output, ItemRoot* item_root);
  void GetRelativePath(std::wstring* text_output);

  template <class Text>
  void GetPath(Text* text) {
    std::wstring path;
    GetPath(&path);
    *text = path.c_str();
  }

  template <class Text>
  void GetPathByRoot(Text* text, ItemRoot* root) {
    std::wstring path;
    GetPathByRoot(&path, root);
    *text = path.c_str();
  }

  template <class Text>
  void GetRelativePath(Text* text) {
    std::wstring path;
    GetRelativePath(&path);
    *text = path.c_str();
  }

  virtual BOOL ActionZip(const ArchivePointer archive, backup::engine::Transfer* action) = 0;
  virtual BOOL ActionCopy(ItemRoot* item_root, backup::engine::Transfer* action) = 0;
  virtual BOOL RemoveLocaly(BOOL, backup::engine::Transfer*) = 0;

  BOOL IsAccessible();

 protected:

  ItemFolder* parent_item_folder_;
  FILETIME last_write_time_;
  DWORD attributes_;
  std::wstring name_;
  std::wstring path_;
  ItemType type_;
  BY_HANDLE_FILE_INFORMATION snapshot_ = {};
  bool snapshot_valid_ = false;
};

using ItemPointer = Item*;
