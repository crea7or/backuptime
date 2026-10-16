// Document modified at : Sunday, May 09, 2010 4:31:25 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

class ItemFolder;
class ItemRoot;

#include "7zip/CE7Zip.h"
#include "engine/transfer.h"

enum TYPE_ITEM { TYPE_ITEM_NULL = 0, TYPE_ITEM_FILE = 1, TYPE_ITEM_FOLDER = 2, TYPE_ITEM_ROOT = 3 };

class Item {
 public:

  enum COPY_FLAGS { CCF_ONLY_NEW = 0x0001, CCF_IF_SIZE = 0x0002 };

  Item(ItemFolder* lp_ceParentItemFolder = NULL);
  virtual ~Item();

  void SetFindData(WIN32_FIND_DATA* lp_stFindFileData);
  bool CaptureSnapshot(const WIN32_FIND_DATA& expected);

  const BY_HANDLE_FILE_INFORMATION* GetSnapshot() const {
    return snapshot_valid_ ? &snapshot_ : nullptr;
  }

  virtual DWORD64 GetSize() {
    return 0;
  };

  virtual void SetSize(DWORD64){};

  LPCWSTR GetName() {
    return m_csName.c_str();
  };

  void SetName(LPCWSTR lp_strName) {
    m_csName = lp_strName;
  };

  LPCWSTR GetPath() {
    return m_csPath.c_str();
  };

  void SetPath(LPCWSTR lp_strPath) {
    m_csPath = lp_strPath;
  };

  DWORD GetAttributes() {
    return m_dwordAttributes;
  };

  void SetAttributes(DWORD l_dwordAttributes) {
    m_dwordAttributes = l_dwordAttributes;
  };

  FILETIME GetLastWriteTime() {
    return m_ftLastWriteTime;
  };

  void SetLastWriteTime(FILETIME l_ftLastWriteTime) {
    m_ftLastWriteTime = l_ftLastWriteTime;
  };

  ItemFolder* GetParentFolder() {
    return mp_ceParentItemFolder;
  };

  void SetParentFolder(ItemFolder* lp_ceParentItemFolder) {
    mp_ceParentItemFolder = lp_ceParentItemFolder;
  };

  TYPE_ITEM GetType() {
    return m_enType;
  };

  virtual void GetMostHighSize(DWORD64* lp_dword64size) {
    if (GetSize() > *lp_dword64size) {
      *lp_dword64size = GetSize();
    }
  }

  void GetPath(std::wstring* lp_csString);
  void GetPathByRoot(std::wstring* lp_csString, ItemRoot* itemRootPtr);
  void GetRelativePath(std::wstring* lp_csString);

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

  virtual BOOL ActionZip(const LP7ZIP lp_ce7ZipFile, backup::engine::Transfer* lp_ceAction) = 0;
  virtual BOOL ActionCopy(ItemRoot* itemRootPtr, backup::engine::Transfer* lp_ceAction) = 0;
  virtual BOOL RemoveLocaly(BOOL, backup::engine::Transfer*) = 0;

  BOOL IsAccessible();

 protected:

  ItemFolder* mp_ceParentItemFolder;
  FILETIME m_ftLastWriteTime;
  DWORD m_dwordAttributes;
  std::wstring m_csName;
  std::wstring m_csPath;
  TYPE_ITEM m_enType;
  BY_HANDLE_FILE_INFORMATION snapshot_ = {};
  bool snapshot_valid_ = false;
};

typedef Item* LPITEM;
