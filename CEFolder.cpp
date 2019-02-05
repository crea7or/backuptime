// Document modified at : Thursday, May 13, 2010 9:13:02 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEFolder.cpp: implementation of the CEFolder class.
#include "stdafx.h"
#include "CEFolder.h"
#include "CEFolderDlg.h"
#include "CEFilterDlg.h"
#include "CEItemsContainer.h"

CEFolder::CEFolder( LPCTSTR lp_strName ) : Entry( TYPE_FOLDER )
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
  Entry::operator = ( l_ceEntry );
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
  LPFOLDER entryPtr = new CEFolder;
  *entryPtr = *this;
  return entryPtr;
}

BOOL CEFolder::Serialize( CArchive* mfcArchivePtr )
{
  BOOL result = TRUE;
  result = Entry::Serialize( mfcArchivePtr );
  if ( mfcArchivePtr->IsStoring())
  {
    *mfcArchivePtr << m_boolContentOnly;
    *mfcArchivePtr << m_boolSubFolders;
  }
  else
  {
    *mfcArchivePtr >> m_boolContentOnly;
    *mfcArchivePtr >> m_boolSubFolders;
  }
  m_ceFilters.Serialize( mfcArchivePtr );
  return result;
}

bool CEFolder::Save( picojson::object& entryObject )
{
  Entry::Save( entryObject, (ENTRY_FIELDS)(FIELD_ALIAS | FIELD_DESCRIPTION ));

  entryObject[ "content_only" ] = picojson::value( m_boolContentOnly ? true : false );
  entryObject[ "sub_folders" ] = picojson::value( m_boolSubFolders ? true : false );

  m_ceFilters.Save( entryObject, "filters" );

  return true;
}

bool CEFolder::Load( picojson::object& entryObject )
{
  Entry::Load( entryObject );

  m_boolContentOnly = ( BOOL )picojson::getBool( entryObject, "content_only", false );
  m_boolSubFolders = ( BOOL )picojson::getBool( entryObject, "sub_folders", false );

  m_ceFilters.Load( entryObject, "filters" );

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
  BOOL result = FALSE;
  if ( l_dwordValue == 0 )
  {
    CEFolderDlg l_ceDlg( this );
    if ( l_ceDlg.DoModal() == IDOK )
    {
      result = TRUE;
    }
  }
  else if ( l_dwordValue == 1 )
  {
    CString l_csFolder;
    if ( CEFile::PickTheFolder( AfxGetMainWnd(), &l_csFolder ))
    {
      SetAlias( l_csFolder );
      result = TRUE;
    }
  }
  Calculate();
  /*	CEFolderDlg l_mfcDlg( this );
    if ( l_mfcDlg.DoModal() == IDOK )
    {
      result = TRUE;
    }*/
  return result;
}

BOOL CEFolder::GetListDispInfo( LVITEM* lp_mfcListItem )
{
  BOOL result = TRUE;
  if ( lp_mfcListItem->mask & LVIF_TEXT )
  {
    switch ( lp_mfcListItem->iSubItem )
    {
      case 0:		// Title
        lp_mfcListItem->pszText = LPTSTR( GetAlias());
        break;
      case 1:		// Filters
        lp_mfcListItem->pszText = LPTSTR( m_ceFilters.GetEntrysNamesList());
        break;
      case 2:		// Size
        lp_mfcListItem->pszText = LPTSTR( LPCTSTR( m_csInfo ));
        break;
    }
  }
  if ( lp_mfcListItem->mask & LVIF_IMAGE )
  {
    lp_mfcListItem->iImage = GetImage();
  }
  return result;
}
