// Document modified at : Wednesday, February 07, 2007 11:57:27 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "abstract_container.h"
#include "engine/interfaces.h"
#include "name_filter.h"

class FiltersContainer : public AbstractContainer, public backup::engine::SelectionFilter {
 public:

  FiltersContainer();
  ~FiltersContainer() override;

  FiltersContainer& operator=(const FiltersContainer& container);
  FiltersContainer(const FiltersContainer& container);

  int AddNew(const EntryType entry_type, const DWORD value = 0, const CEListCtrlPointer list_ctrl = NULL) override;
  void SetColumnsWidth(CEListCtrlPointer, int = 0) override;
  void AddListCtrlColumns(CEListCtrl* list_ctrl, const BOOL two_columns = TRUE) override;

  EntryPointer GetNew(const EntryType) override;

  BOOL CheckThePath(LPCWSTR path);
  BOOL CheckThePath(WIN32_FIND_DATA* find_data);

  BOOL Accept(WIN32_FIND_DATA* data) override {
    return CheckThePath(data);
  }

  bool FilterFolders() override {
    return GetFlags()->GetFlag(enFILTERS_FOLDERS) != FALSE;
  }

  BOOL MatchBy(LPCWSTR alias);
  BOOL MatchBy(WIN32_FIND_DATA* find_data);

  int GetMode() {
    return mode_;
  }

  BOOL GetModeBool();

  void SetMode(const int mode) {
    mode_ = mode;
  }

  BitFlagsPointer GetFlags() {
    return &flags_;
  }

  bool Save(picojson::object& entry_object, const LPSTR name) override;
  bool Load(picojson::object& entry_object, const LPSTR name) override;

 protected:

  int mode_;

  BitFlags flags_;

  // 0 - Include
  // 1 - Exclude
};

using FiltersContainerPointer = FiltersContainer*;
