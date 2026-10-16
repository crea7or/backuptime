// Document modified at : Wednesday, February 07, 2007 11:57:27 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "abstract_container.h"
#include "engine/interfaces.h"
#include "name_filter.h"

class FiltersContainer : public AbstractContainer, public backup::engine::SelectionFilter {
 public:

  FiltersContainer();
  virtual ~FiltersContainer();

  FiltersContainer& operator=(const FiltersContainer& l_ceContainer);
  FiltersContainer(const FiltersContainer& l_ceContainer);

  int AddNew(const TYPE_ENTRY entryType, const DWORD l_dwordValue = 0, const LPELISTCTRL listCtrlPtr = NULL);
  virtual void SetColumnsWidth(LPELISTCTRL, int = 0);
  void AddListCtrlColumns(CEListCtrl* listCtrlPtr, const BOOL twoColumns = TRUE);

  virtual LPENTRY GetNew(const TYPE_ENTRY);

  BOOL CheckThePath(LPCWSTR lp_strPath);
  BOOL CheckThePath(WIN32_FIND_DATA* lp_stFindData);

  BOOL Accept(WIN32_FIND_DATA* data) override {
    return CheckThePath(data);
  }

  bool FilterFolders() override {
    return GetFlags()->GetFlag(enFILTERS_FOLDERS) != FALSE;
  }

  BOOL MatchBy(LPCWSTR lp_strAlias);
  BOOL MatchBy(WIN32_FIND_DATA* lp_stFindData);

  int GetMode() {
    return m_intMode;
  }

  BOOL GetModeBool();

  void SetMode(const int l_intMode) {
    m_intMode = l_intMode;
  }

  LPNET_BIT_FLAGS GetFlags() {
    return &m_stFlags;
  }

  virtual bool Save(picojson::object& entryObject, const LPSTR name);
  virtual bool Load(picojson::object& entryObject, const LPSTR name);

 protected:

  int m_intMode;

  NET_BIT_FLAGS m_stFlags;

  // 0 - Include
  // 1 - Exclude
};

typedef FiltersContainer* LPFILTERSCONTAINER;
