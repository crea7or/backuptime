// Document modified at : Wednesday, February 07, 2007 11:57:27 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEFiltersContainer.h: interface for the CEFiltersContainer class.
#pragma once

#include "CEAbstractContainer.h"
#include "CEFilter.h"

class CEFiltersContainer : public CEAbstractContainer
{
public:
  CEFiltersContainer();
  virtual ~CEFiltersContainer();

  CEFiltersContainer& operator=( const CEFiltersContainer& l_ceContainer );
  CEFiltersContainer( const CEFiltersContainer &l_ceContainer );

  int AddNew( const TYPE_ENTRY l_enType, const DWORD l_dwordValue = 0, const LPELISTCTRL lp_ceListCtrl = NULL );
  virtual void SetColumnsWidth( LPELISTCTRL, int = 0 );
  void AddListCtrlColumns( CEListCtrl* lp_ceListCtrl, const BOOL l_boolTwoColumns = TRUE );

  virtual LPENTRY GetNew( const TYPE_ENTRY );
  virtual BOOL Serialize( CArchive* lp_mfcArchive );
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



typedef CEFiltersContainer* LPFILTERSCONTAINER;
