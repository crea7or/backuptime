// Document modified at : Wednesday, February 07, 2007 11:57:27 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "abstract_container.h"
#include "name_filter.h"

class FiltersContainer : public AbstractContainer
{
public:
  FiltersContainer();
  virtual ~FiltersContainer();

  FiltersContainer& operator=( const FiltersContainer& l_ceContainer );
  FiltersContainer( const FiltersContainer &l_ceContainer );

  int AddNew( const TYPE_ENTRY entryType, const DWORD l_dwordValue = 0, const LPELISTCTRL llstCtrlPtr = NULL );
  virtual void SetColumnsWidth( LPELISTCTRL, int = 0 );
  void AddListCtrlColumns( CEListCtrl* llstCtrlPtr, const BOOL l_boolTwoColumns = TRUE );

  virtual LPENTRY GetNew( const TYPE_ENTRY );
  virtual BOOL Serialize( CArchive* mfcArchivePtr );
  virtual bool Save( picojson::object& entryObject, const LPSTR name );
  virtual bool Load( picojson::object& entryObject, const LPSTR name );

  BOOL CheckThePath( LPCTSTR lp_strPath );
  BOOL CheckThePath( WIN32_FIND_DATA* lp_stFindData );

  BOOL MatchBy( LPCTSTR lp_strAlias );
  BOOL MatchBy( WIN32_FIND_DATA* lp_stFindData );

  int GetMode()
  {
    return m_intMode;
  }
  BOOL GetModeBool();
  void SetMode( const int l_intMode )
  {
    m_intMode = l_intMode;
  }

  LPNET_BIT_FLAGS GetFlags()
  {
    return &m_stFlags;
  }

protected:

  int m_intMode;

  NET_BIT_FLAGS m_stFlags;

  // 0 - Include
  // 1 - Exclude

};



typedef FiltersContainer* LPFILTERSCONTAINER;
