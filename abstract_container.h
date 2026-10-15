// Document modified at : Wednesday, March 25, 2009 12:15:14 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEAbstractContainer.h: interface for the CEAbstractContainer class.
#pragma once

#include <limits>
#include <memory>
#include <stdexcept>
#include <vector>

#include "CEListCtrl.h"
#include "entry.h"

class AbstractContainer {
 public:

  AbstractContainer();
  virtual ~AbstractContainer();

  AbstractContainer& operator=(const AbstractContainer& l_ceAbstractContainer);
  AbstractContainer(const AbstractContainer& l_ceAbstractContainer);

  LPENTRY GetFirstEntry() {
    entry_iterator_ = 0;
    return GetNextEntry();
  };

  LPENTRY GetNextEntry() {
    if (entry_iterator_ < entries.size()) {
      return entries[entry_iterator_++].get();
    }
    return nullptr;
  };

  LPENTRY GetEntry(const int l_intIndex) {
    return entries.at(l_intIndex).get();
  };

  const Entry* GetEntry(int index) const {
    return entries.at(index).get();
  }

  void GetBackIterator() {
    if (entry_iterator_ > 0) {
      --entry_iterator_;
    }
  };

  virtual int AddEntry(const LPENTRY entryPtr) {
    std::unique_ptr<Entry> entry(entryPtr);
    if (!entry) {
      throw std::invalid_argument("An entry cannot be null");
    }
    if (entries.size() >= static_cast<size_t>(std::numeric_limits<int>::max())) {
      throw std::length_error("Too many entries for the Windows list control");
    }
    entries.push_back(std::move(entry));
    return static_cast<int>(entries.size() - 1);
  };

  BOOL DeleteEntry(const LPENTRY entryPtr);
  BOOL DeleteEntryPlus(const LPELISTCTRL listCtrlPtr);

  virtual BOOL EditEntry(const LPELISTCTRL listCtrlPtr, const DWORD l_dwordValue = 0);
  virtual int AddNew(const TYPE_ENTRY, const DWORD l_dwordValue = 0, const LPELISTCTRL listCtrlPtr = NULL);
  virtual BOOL AddNewCopy(const LPENTRY entryPtr, const LPELISTCTRL listCtrlPtr = NULL);
  virtual int AddAndList(const LPENTRY entryPtr, const LPELISTCTRL listCtrlPtr = NULL);
  virtual void AddListCtrlColumns(LPELISTCTRL listCtrlPtr, const BOOL twoColumns = TRUE);
  virtual void AddItemsToListCtrl(const LPELISTCTRL listCtrlPtr, const BOOL l_boolOnlyNew = FALSE);
  virtual void SetColumnsWidth(LPELISTCTRL, int = 0) = 0;

  int SearchBy(const LPENTRY entryPtr);
  int SearchBy(LPCWSTR lp_strAlias);
  LPENTRY GetByAlias(LPCWSTR lp_strAlias);
  LPCWSTR GetEntrysNamesList();
  virtual LPENTRY GetNew(const TYPE_ENTRY) = 0;

  virtual bool Save(picojson::object& entryObject, const LPSTR name);
  virtual bool Load(picojson::object& entryObject, const LPSTR name);

  BOOL GetUserAccess() {
    return m_boolUserAccess;
  };

  int GetEntriesCount() const {
    return static_cast<int>(entries.size());
  };

  void DeleteAll() {
    entries.clear();
    entry_iterator_ = 0;
  };

  static BOOL IsSelectedReadOnly(const LPELISTCTRL);
  static LPENTRY GetEntryFromList(const LPELISTCTRL);
  static BOOL IsValid(AbstractContainer*);

 protected:

  BOOL m_boolUserAccess;
  BOOL m_boolTwoColumns;
  std::vector<std::unique_ptr<Entry>> entries;
  size_t entry_iterator_ = 0;
  CString m_csEntrysNamesList;

  int m_intEntry;
};

typedef AbstractContainer* LPABSTRACTCONTAINER;
