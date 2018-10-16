// Document modified at : Thursday, May 13, 2010 9:13:02 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEFolder.cpp: implementation of the CEFolder class.
#include "stdafx.h"
#include "CEFolder.h"
#include "CEFolderDlg.h"
#include "CEFilterDlg.h"
#include "CEItemsContainer.h"

CEFolder::CEFolder( LPCTSTR lp_strName ) : CEEntry( TYPE_FOLDER )
{
  SetContent( FALSE );
  SetSubFolders( TRUE );
  if ( lp_strName != NULL )
  {
    SetAlias( lp_strName );
    Calculate();
  }
}

CEFolder::~CEFolder()
{}

CEFolder& CEFolder::operator=( const CEFolder& l_ceEntry )
{
  CEEntry::operator = ( l_ceEntry );
  m_ceFilters = l_ceEntry.m_ceFilters;
  m_dword64Size = l_ceEntry.m_dword64Size;
  m_dword64Folders = l_ceEntry.m_dword64Folders;
  m_dword64Files = l_ceEntry.m_dword64Files;
  m_boolContentOnly = l_ceEntry.m_boolContentOnly;
  m_boolSubFolders = l_ceEntry.m_boolSubFolders;
  return *this;
}

CEFolder::CEFolder( const CEFolder &l_ceEntry )
{
  *this = l_ceEntry;
}

void CEFolder::SetSubFolders( const BOOL l_boolSubFolders )
{
  m_boolSubFolders = l_boolSubFolders;
}

BOOL CEFolder::GetSubFolders()
{
  return m_boolSubFolders;
}

void CEFolder::SetContent( BOOL l_boolContent )
{
  m_boolContentOnly = l_boolContent;
}

BOOL CEFolder::GetContent()
{
  return m_boolContentOnly;
}

int CEFolder::GetImage()
{
  return ICON_FOLDER;
}

LPFILTERSCONTAINER CEFolder::GetFilters()
{
  return &m_ceFilters;
}

LPENTRY CEFolder::GetNewCopy()
{
  LPFOLDER lp_ceEntry = new CEFolder;
  *lp_ceEntry = *this;
  return lp_ceEntry;
}

BOOL CEFolder::Serialize( CArchive* lp_mfcArchive )
{
  BOOL l_boolResult = TRUE;
  l_boolResult = CEEntry::Serialize( lp_mfcArchive );
  if ( lp_mfcArchive->IsStoring() )
  {
    *lp_mfcArchive << m_boolContentOnly;
    *lp_mfcArchive << m_boolSubFolders;
  }
  else
  {
    *lp_mfcArchive >> m_boolContentOnly;
    *lp_mfcArchive >> m_boolSubFolders;
  }
  m_ceFilters.Serialize( lp_mfcArchive );
  return l_boolResult;
}

bool CEFolder::Save( picojson::object& entryObject )
{
  CEEntry::Save( entryObject );

  entryObject[ "content_only" ] = picojson::value( m_boolContentOnly ? true : false );
  entryObject[ "sub_folders" ] = picojson::value( m_boolSubFolders ? true : false );

  picojson::array filters;
  m_ceFilters.Save( filters );
  entryObject[ "filters" ].set< picojson::value::array >( filters );


  return true;
}

bool CEFolder::Load( picojson::object& entryObject )
{
  CEEntry::Load( entryObject );

  m_boolContentOnly = ( BOOL )picojson::getBool( entryObject, "content_only", false );
  m_boolSubFolders = ( BOOL )picojson::getBool( entryObject, "sub_folders", false );

  auto filtersIter = entryObject.find( "filters" );
  if ( filtersIter != entryObject.end() && filtersIter->second.is<picojson::array>() )
  {
    m_ceFilters.Load( filtersIter->second.get<picojson::array>() );
  }

  return true;
}

void CEFolder::Calculate()
{
  if ( Core()->GetSystemSet()->m_boolCheckFoldersSize )
  {
    CWaitCursor l_mfcCursor;
    CEItemsContainer l_ceItemsContainer;
    l_ceItemsContainer.AddFolder( this );
    m_dword64Size = l_ceItemsContainer.GetFilesSize();
    m_dword64Folders = l_ceItemsContainer.GetTypesCount( TYPE_ITEM_FOLDER );
    m_dword64Files = l_ceItemsContainer.GetTypesCount( TYPE_ITEM_FILE );
    CEHelper::MakeBytesSizeString( &m_csInfo, m_dword64Size );
  }
}

BOOL CEFolder::Edit( DWORD l_dwordValue )
{
  BOOL l_boolResult = FALSE;
  if ( l_dwordValue == 0 )
  {
    CEFolderDlg l_ceDlg( this );
    if ( l_ceDlg.DoModal() == IDOK )
    {
      l_boolResult = TRUE;
    }
  }
  else if ( l_dwordValue == 1 )
  {
    CString l_csFolder;
    if ( CEFile::PickTheFolder( AfxGetMainWnd(), &l_csFolder ) )
    {
      SetAlias( l_csFolder );
      l_boolResult = TRUE;
    }
  }
  Calculate();
  /*	CEFolderDlg l_mfcDlg( this );
    if ( l_mfcDlg.DoModal() == IDOK )
    {
      l_boolResult = TRUE;
    }*/
  return l_boolResult;
}

BOOL CEFolder::GetListDispInfo( LVITEM* lp_mfcListItem )
{
  BOOL l_boolResult = TRUE;
  if ( lp_mfcListItem->mask & LVIF_TEXT )
  {
    switch ( lp_mfcListItem->iSubItem )
    {
      case 0:		// Title
        lp_mfcListItem->pszText = LPTSTR( GetAlias() );
        break;
      case 1:		// Filters
        lp_mfcListItem->pszText = LPTSTR( m_ceFilters.GetEntrysNamesList() );
        break;
      case 2:		// Size
        lp_mfcListItem->pszText = LPTSTR( LPCTSTR( m_csInfo ) );
        break;
    }
  }
  if ( lp_mfcListItem->mask & LVIF_IMAGE )
  {
    lp_mfcListItem->iImage = GetImage();
  }
  return l_boolResult;
}
