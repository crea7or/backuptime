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
  AbstractContainer::operator =( l_ceContainer );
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
  LPENTRY entryPtr = NULL;
  switch ( l_enType )
  {
    case TYPE_FILTER:
      entryPtr = new CEFilter;
      break;
  }
  return entryPtr;
}

void CEFiltersContainer::AddListCtrlColumns( CEListCtrl* llstCtrlPtr, const BOOL /*l_boolTwoColumns*/ )
{
  AbstractContainer::AddListCtrlColumns( llstCtrlPtr );

  int l_intListCtrlSize;
  CRect l_mfcRect;
  llstCtrlPtr->GetClientRect( l_mfcRect );
  l_intListCtrlSize = l_mfcRect.Width();

  CString l_csString;
  LVCOLUMN l_stColumn;
  l_stColumn.mask = LVCF_TEXT | LVCF_WIDTH;
  l_stColumn.cx = l_intListCtrlSize;
  Core()->GetLanguage()->GetString( 0x86, 0x00, &l_csString );
  l_stColumn.pszText = LPTSTR( LPCTSTR( l_csString ));
  llstCtrlPtr->InsertColumn( 0, &l_stColumn );
}

void CEFiltersContainer::SetColumnsWidth( LPELISTCTRL llstCtrlPtr, int l_intWidth )
{
  llstCtrlPtr->SetColumnWidth( 0, l_intWidth );
}

int CEFiltersContainer::AddNew( const TYPE_ENTRY l_enType, const DWORD l_dwordValue, const LPELISTCTRL llstCtrlPtr )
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
        l_intReturn = AddAndList( lp_ceFilter, llstCtrlPtr );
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
    l_intReturn = AbstractContainer::AddNew( l_enType, l_dwordValue, llstCtrlPtr );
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
  BOOL result = FALSE;
  LPFILTER lp_ceFilter = dynamic_cast< LPFILTER >( GetFirstEntry());
  while ( lp_ceFilter != NULL )
  {
    if ( lp_ceFilter->Match( lp_strAlias ))
    {
      result = TRUE;
      break;
    }
    lp_ceFilter = dynamic_cast< LPFILTER >( GetNextEntry());
  };
  return result;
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
  BOOL result = FALSE;

  if (( GetFlags()->GetFlag( enFILTERS_HIDDEN ) == TRUE ) && (( lp_stFindData->dwFileAttributes & FILE_ATTRIBUTE_HIDDEN ) > 0 ))
  {
    result = TRUE;
  }
  else if (( GetFlags()->GetFlag( enFILTERS_SYSTEM ) == TRUE ) && (( lp_stFindData->dwFileAttributes & FILE_ATTRIBUTE_SYSTEM ) > 0 ))
  {
    result = TRUE;
  }
  else if (( GetFlags()->GetFlag( enFILTERS_SYMLINK ) == TRUE ) && (( lp_stFindData->dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT ) > 0 ))
  {
    result = TRUE;
  }
  else
  {
    result = MatchBy( lp_stFindData->cFileName );
  }

  return result;
}

BOOL CEFiltersContainer::GetModeBool()
{
  // 1 - Include
  // 0 - Exclude
  BOOL result = FALSE;
  if ( m_intMode == 1 )
  {
    result = TRUE;
  }
  return result;
}

BOOL CEFiltersContainer::Serialize( CArchive* mfcArchivePtr )
{
  BOOL result = TRUE;
  AbstractContainer::Serialize( mfcArchivePtr );
  DWORD l_dwordFlags = GetFlags()->GetFlags();
  if ( mfcArchivePtr->IsStoring())
  {
    *mfcArchivePtr << m_intMode;
    *mfcArchivePtr << l_dwordFlags;
  }
  else
  {
    if ( GetVersion() > 0 )
    {
      *mfcArchivePtr >> m_intMode;
    }
    if ( GetVersion() >= FILTERSCONTAINER_VERSION )
    {
      *mfcArchivePtr >> l_dwordFlags;
      GetFlags()->SetFlags( l_dwordFlags );
    }
  }
  SetVersion( FILTERSCONTAINER_VERSION );
  return result;
}

bool CEFiltersContainer::Save( picojson::object& entryObject, const LPSTR name )
{
  AbstractContainer::Save( entryObject, name );

  DWORD l_dwordFlags = GetFlags()->GetFlags();
  entryObject[ "filters_exclude_mode" ] = picojson::value( ( bool )(m_intMode == 0 ));
  entryObject[ "filters_flags" ] = picojson::value( ( int64_t )l_dwordFlags );

  return true;
}

bool CEFiltersContainer::Load( picojson::object& entryObject, const LPSTR name )
{
  AbstractContainer::Load( entryObject, name );

  m_intMode = picojson::getBool( entryObject, "filters_exclude_mode", true ) ? 0 : 1;
  GetFlags()->SetFlags(( DWORD )picojson::getInt64( entryObject, "filters_flags", 0 ));

  return true;
}
