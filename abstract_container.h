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

  AbstractContainer& operator=(const AbstractContainer& abstract_container);
  AbstractContainer(const AbstractContainer& abstract_container);

  EntryPointer GetFirstEntry() {
    entry_iterator_ = 0;
    return GetNextEntry();
  };

  EntryPointer GetNextEntry() {
    if (entry_iterator_ < entries_.size()) {
      return entries_[entry_iterator_++].get();
    }
    return nullptr;
  };

  EntryPointer GetEntry(const int index) {
    return entries_.at(index).get();
  };

  const Entry* GetEntry(int index) const {
    return entries_.at(index).get();
  }

  void GetBackIterator() {
    if (entry_iterator_ > 0) {
      --entry_iterator_;
    }
  };

  virtual int AddEntry(const EntryPointer observed_entry) {
    std::unique_ptr<Entry> entry(observed_entry);
    if (!entry) {
      throw std::invalid_argument("An entry cannot be null");
    }
    if (entries_.size() >= static_cast<size_t>(std::numeric_limits<int>::max())) {
      throw std::length_error("Too many entries for the Windows list control");
    }
    entries_.push_back(std::move(entry));
    return static_cast<int>(entries_.size() - 1);
  };

  BOOL DeleteEntry(const EntryPointer entry);
  BOOL DeleteEntryPlus(const CEListCtrlPointer list_ctrl);

  virtual BOOL EditEntry(const CEListCtrlPointer list_ctrl, const DWORD value = 0);
  virtual int AddNew(const EntryType, const DWORD value = 0, const CEListCtrlPointer list_ctrl = NULL);
  virtual BOOL AddNewCopy(const EntryPointer entry, const CEListCtrlPointer list_ctrl = NULL);
  virtual int AddAndList(const EntryPointer entry, const CEListCtrlPointer list_ctrl = NULL);
  virtual void AddListCtrlColumns(CEListCtrlPointer list_ctrl, const BOOL two_columns = TRUE);
  virtual void AddItemsToListCtrl(const CEListCtrlPointer list_ctrl, const BOOL only_new = FALSE);
  virtual void SetColumnsWidth(CEListCtrlPointer, int = 0) = 0;

  int SearchBy(const EntryPointer entry);
  int SearchBy(LPCWSTR alias);
  EntryPointer GetByAlias(LPCWSTR alias);
  LPCWSTR GetEntrysNamesList();
  virtual EntryPointer GetNew(const EntryType) = 0;

  virtual bool Save(picojson::object& entry_object, const LPSTR name);
  virtual bool Load(picojson::object& entry_object, const LPSTR name);

  BOOL GetUserAccess() {
    return user_access_;
  };

  int GetEntriesCount() const {
    return static_cast<int>(entries_.size());
  };

  void DeleteAll() {
    entries_.clear();
    entry_iterator_ = 0;
  };

  static BOOL IsSelectedReadOnly(const CEListCtrlPointer);
  static EntryPointer GetEntryFromList(const CEListCtrlPointer);
  static BOOL IsValid(AbstractContainer*);

 protected:

  BOOL user_access_;
  BOOL two_columns_;
  std::vector<std::unique_ptr<Entry>> entries_;
  size_t entry_iterator_ = 0;
  CString entry_names_;

  int entry_type_;
};

using AbstractContainerPointer = AbstractContainer*;
