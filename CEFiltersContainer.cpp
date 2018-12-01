// Document modified at : Sunday, October 16, 2016 2:16:37 AM , by user : Pavel , from computer : CREA7OR
// CEFiltersContainer.cpp: implementation of the CEFiltersContainer class.
#include "stdafx.h"
#include "CEFiltersContainer.h"
#include "CEFilterDlg.h"

#define FILTERSCONTAINER_VERSION 2

CEFiltersContainer::CEFiltersContainer()
{
  m_intMode = 0;
  m_stFlags.SetFlags( 0 );

  SetVersion( FILTERSCONTAINER_VERSION );
}

CEFiltersContainer::~CEFiltersContainer()
{}

CEFiltersContainer& CEFiltersContainer::operator=( const CEFiltersContainer& l_ceContainer )
{
  CEAbstractContainer::operator =( l_ceContainer );
  m_intMode = l_ceContainer.m_intMode;
  m_stFlags = l_ceContainer.m_stFlags;
  return *this;
}

CEFiltersContainer::CEFiltersContainer( const CEFiltersContainer &l_ceContainer )
{
  *this = l_ceContainer;
}

LPENTRY CEFiltersContainer::GetNew( const TYPE_ENTRY l_enType )
{
  LPENTRY lp_ceEntry = NULL;
  switch ( l_enType )
  {
    case TYPE_FILTER:
      lp_ceEntry = new CEFilter;
      break;
  }
  return lp_ceEntry;
}

void CEFiltersContainer::AddListCtrlColumns( CEListCtrl* lp_ceListCtrl, const BOOL /*l_boolTwoColumns*/ )
{
  CEAbstractContainer::AddListCtrlColumns( lp_ceListCtrl );

  int l_intListCtrlSize;
  CRect l_mfcRect;
  lp_ceListCtrl->GetClientRect( l_mfcRect );
  l_intListCtrlSize = l_mfcRect.Width();

  CString l_csString;
  LVCOLUMN l_stColumn;
  l_stColumn.mask = LVCF_TEXT | LVCF_WIDTH;
  l_stColumn.cx = l_intListCtrlSize;
  Core()->GetLanguage()->GetString( 0x86, 0x00, &l_csString );
  l_stColumn.pszText = LPTSTR( LPCTSTR( l_csString ));
  lp_ceListCtrl->InsertColumn( 0, &l_stColumn );
}

void CEFiltersContainer::SetColumnsWidth( LPELISTCTRL lp_ceListCtrl, int l_intWidth )
{
  lp_ceListCtrl->SetColumnWidth( 0, l_intWidth );
}

int CEFiltersContainer::AddNew( const TYPE_ENTRY l_enType, const DWORD l_dwordValue, const LPELISTCTRL lp_ceListCtrl )
{
  int l_intReturn = -1;
  if ( l_enType == TYPE_FILTER )
  {
    LPFILTER lp_ceFilter = new CEFilter;
    CEFilterDlg l_mfcDialog( lp_ceFilter );
    if ( l_mfcDialog.DoModal() == IDOK )
    {
      if ( SearchBy( lp_ceFilter->GetAlias()) != -1 )
      {
        Core()->GetLanguage()->Warning( 0x06, lp_ceFilter->GetAlias());
        delete lp_ceFilter;
        lp_ceFilter = NULL;
      }
      else
      {
        l_intReturn = AddAndList( lp_ceFilter, lp_ceListCtrl );
      }
    }
    else
    {
      delete lp_ceFilter;
      lp_ceFilter = NULL;
    }
  }
  else
  {
    l_intReturn = CEAbstractContainer::AddNew( l_enType, l_dwordValue, lp_ceListCtrl );
  }
  return l_intReturn;
}

BOOL CEFiltersContainer::CheckThePath( LPCTSTR lp_strPath )
{
  if ( MatchBy( lp_strPath ) == FALSE )
  {
    return !GetModeBool();
  }
  else
  {
    return GetModeBool();
  }
}

BOOL CEFiltersContainer::MatchBy( LPCTSTR lp_strAlias )
{
  BOOL l_boolResult = FALSE;
  LPFILTER lp_ceFilter = dynamic_cast< LPFILTER >( GetFirstEntry());
  while ( lp_ceFilter != NULL )
  {
    if ( lp_ceFilter->Match( lp_strAlias ))
    {
      l_boolResult = TRUE;
      break;
    }
    lp_ceFilter = dynamic_cast< LPFILTER >( GetNextEntry());
  };
  return l_boolResult;
}

BOOL CEFiltersContainer::CheckThePath( WIN32_FIND_DATA* lp_stFindData )
{
  if ( MatchBy( lp_stFindData ) == FALSE )
  {
    return !GetModeBool();
  }
  else
  {
    return GetModeBool();
  }
}

BOOL CEFiltersContainer::MatchBy( WIN32_FIND_DATA* lp_stFindData )
{
  BOOL l_boolResult = FALSE;

  if (( GetFlags()->GetFlag( enFILTERS_HIDDEN ) == TRUE ) && (( lp_stFindData->dwFileAttributes & FILE_ATTRIBUTE_HIDDEN ) > 0 ))
  {
    l_boolResult = TRUE;
  }
  else if (( GetFlags()->GetFlag( enFILTERS_SYSTEM ) == TRUE ) && (( lp_stFindData->dwFileAttributes & FILE_ATTRIBUTE_SYSTEM ) > 0 ))
  {
    l_boolResult = TRUE;
  }
  else if (( GetFlags()->GetFlag( enFILTERS_SYMLINK ) == TRUE ) && (( lp_stFindData->dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT ) > 0 ))
  {
    l_boolResult = TRUE;
  }
  else
  {
    l_boolResult = MatchBy( lp_stFindData->cFileName );
  }

  return l_boolResult;
}

BOOL CEFiltersContainer::GetModeBool()
{
  // 1 - Include
  // 0 - Exclude
  BOOL l_boolResult = FALSE;
  if ( m_intMode == 1 )
  {
    l_boolResult = TRUE;
  }
  return l_boolResult;
}

BOOL CEFiltersContainer::Serialize( CArchive* lp_mfcArchive )
{
  BOOL l_boolResult = TRUE;
  CEAbstractContainer::Serialize( lp_mfcArchive );
  DWORD l_dwordFlags = GetFlags()->GetFlags();
  if ( lp_mfcArchive->IsStoring())
  {
    *lp_mfcArchive << m_intMode;
    *lp_mfcArchive << l_dwordFlags;
  }
  else
  {
    if ( GetVersion() > 0 )
    {
      *lp_mfcArchive >> m_intMode;
    }
    if ( GetVersion() >= FILTERSCONTAINER_VERSION )
    {
      *lp_mfcArchive >> l_dwordFlags;
      GetFlags()->SetFlags( l_dwordFlags );
    }
  }
  SetVersion( FILTERSCONTAINER_VERSION );
  return l_boolResult;
}

bool CEFiltersContainer::Save( picojson::object& entryObject, const LPSTR name )
{
  CEAbstractContainer::Save( entryObject, name );

  DWORD l_dwordFlags = GetFlags()->GetFlags();
  entryObject[ "filters_exclude_mode" ] = picojson::value( ( bool )(m_intMode == 0 ));
  entryObject[ "filters_flags" ] = picojson::value( ( int64_t )l_dwordFlags );

  return true;
}

bool CEFiltersContainer::Load( picojson::object& entryObject, const LPSTR name )
{
  CEAbstractContainer::Load( entryObject, name );

  m_intMode = picojson::getBool( entryObject, "filters_exclude_mode", true ) ? 0 : 1;
  GetFlags()->SetFlags(( DWORD )picojson::getInt64( entryObject, "filters_flags", 0 ));

  return true;
}
