// Document modified at : Sunday, October 16, 2016 2:16:37 AM , by user : Pavel , from computer : CREA7OR
#include "stdafx.h"
#include "filters_container.h"
#include "filter_dialog.h"

FiltersContainer::FiltersContainer()
{
  m_intMode = 0;
  m_stFlags.SetFlags( 0 );
  respectGitIgnore = false;
}

FiltersContainer::~FiltersContainer()
{}

FiltersContainer& FiltersContainer::operator=( const FiltersContainer& l_ceContainer )
{
  AbstractContainer::operator =( l_ceContainer );
  m_intMode = l_ceContainer.m_intMode;
  m_stFlags = l_ceContainer.m_stFlags;
  respectGitIgnore = l_ceContainer.respectGitIgnore;
  return *this;
}

FiltersContainer::FiltersContainer( const FiltersContainer &l_ceContainer )
{
  *this = l_ceContainer;
}

LPENTRY FiltersContainer::GetNew( const TYPE_ENTRY entryType )
{
  LPENTRY entryPtr = NULL;
  switch ( entryType )
  {
    case TYPE_FILTER:
      entryPtr = new Filter;
      break;
  }
  return entryPtr;
}

void FiltersContainer::AddListCtrlColumns( CEListCtrl* listCtrlPtr, const BOOL /*twoColumns*/ )
{
  AbstractContainer::AddListCtrlColumns( listCtrlPtr );

  int l_intListCtrlSize;
  CRect l_mfcRect;
  listCtrlPtr->GetClientRect( l_mfcRect );
  l_intListCtrlSize = l_mfcRect.Width();

  CString l_csString;
  LVCOLUMN l_stColumn;
  l_stColumn.mask = LVCF_TEXT | LVCF_WIDTH;
  l_stColumn.cx = l_intListCtrlSize;
  Core()->GetLanguage()->GetString( 0x86, 0x00, &l_csString );
  l_stColumn.pszText = LPWSTR( LPCWSTR( l_csString ));
  listCtrlPtr->InsertColumn( 0, &l_stColumn );
}

void FiltersContainer::SetColumnsWidth( LPELISTCTRL listCtrlPtr, int l_intWidth )
{
  listCtrlPtr->SetColumnWidth( 0, l_intWidth );
}

int FiltersContainer::AddNew( const TYPE_ENTRY entryType, const DWORD l_dwordValue, const LPELISTCTRL listCtrlPtr )
{
  int l_intReturn = -1;
  if ( entryType == TYPE_FILTER )
  {
    LPFILTER lp_ceFilter = new Filter;
    FilterDialog l_mfcDialog( lp_ceFilter );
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
        l_intReturn = AddAndList( lp_ceFilter, listCtrlPtr );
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
    l_intReturn = AbstractContainer::AddNew( entryType, l_dwordValue, listCtrlPtr );
  }
  return l_intReturn;
}

BOOL FiltersContainer::CheckThePath( LPCWSTR lp_strPath )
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

BOOL FiltersContainer::MatchBy( LPCWSTR lp_strAlias )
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

BOOL FiltersContainer::CheckThePath( WIN32_FIND_DATA* lp_stFindData )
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

BOOL FiltersContainer::CheckTheFolder( WIN32_FIND_DATA* lp_stFindData )
{
  if ( GetFlags()->GetFlag( enFILTERS_FOLDERS ))
  {
    return CheckThePath( lp_stFindData );
  }
  // in include mode a folder without the flagged attribute would stop the walk at the root,
  // so without "Apply name filters to folders" attributes only leave folders out
  if ( !GetModeBool() && MatchByAttributes( lp_stFindData->dwFileAttributes ))
  {
    return FALSE;
  }
  return TRUE;
}

BOOL FiltersContainer::MatchByAttributes( DWORD l_dwordAttributes )
{
  return (( GetFlags()->GetFlag( enFILTERS_HIDDEN ) == TRUE ) && (( l_dwordAttributes & FILE_ATTRIBUTE_HIDDEN ) > 0 )) ||
         (( GetFlags()->GetFlag( enFILTERS_SYSTEM ) == TRUE ) && (( l_dwordAttributes & FILE_ATTRIBUTE_SYSTEM ) > 0 )) ||
         (( GetFlags()->GetFlag( enFILTERS_SYMLINK ) == TRUE ) && (( l_dwordAttributes & FILE_ATTRIBUTE_REPARSE_POINT ) > 0 ));
}

BOOL FiltersContainer::MatchBy( WIN32_FIND_DATA* lp_stFindData )
{
  return MatchByAttributes( lp_stFindData->dwFileAttributes ) || MatchBy( lp_stFindData->cFileName );
}

BOOL FiltersContainer::GetModeBool()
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

bool FiltersContainer::Save( picojson::object& entryObject, const LPSTR name )
{
  AbstractContainer::Save( entryObject, name );

  DWORD l_dwordFlags = GetFlags()->GetFlags();
  entryObject[ "filters_exclude_mode" ] = picojson::value( ( bool )(m_intMode == 0 ));
  entryObject[ "filters_flags" ] = picojson::value( ( int64_t )l_dwordFlags );
  entryObject[ "respect_gitignore" ] = picojson::value( respectGitIgnore );

  return true;
}

bool FiltersContainer::Load( picojson::object& entryObject, const LPSTR name )
{
  AbstractContainer::Load( entryObject, name );

  m_intMode = picojson::getBool( entryObject, "filters_exclude_mode", true ) ? 0 : 1;
  GetFlags()->SetFlags(( DWORD )picojson::getInt64( entryObject, "filters_flags", 0 ));
  respectGitIgnore = picojson::getBool( entryObject, "respect_gitignore", false );

  return true;
}
