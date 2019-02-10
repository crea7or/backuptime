// Document modified at : Thursday, May 13, 2010 9:18:09 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"
#include "folder_dynamic.h"
#include "folder_dynamic_dialog.h"
#include "folder_dialog.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

FolderDynamic::FolderDynamic() : FilesFolder( NULL )
{
  m_enType = TYPE_FOLDER_DYNAMIC;
}

FolderDynamic::~FolderDynamic()
{}

LPENTRY FolderDynamic::GetNewCopy()
{
  LPFOLDERDYNAMIC entryPtr = new FolderDynamic;
  *entryPtr = *this;
  return entryPtr;
}

int FolderDynamic::GetImage()
{
  return ICON_FOLDER_DYNAMIC;
}

LPCTSTR FolderDynamic::GetConfiguration()
{
  return m_csConfiguration;
}

void FolderDynamic::SetConfiguration( LPCTSTR lp_strConfig )
{
  m_csConfiguration = lp_strConfig;
}

bool FolderDynamic::Save( picojson::object& entryObject )
{
  FilesFolder::Save( entryObject );

  if ( m_csConfiguration.GetLength() )
  {
    entryObject[ "configuration" ] = picojson::value( StringUtils::ToUtf8( m_csConfiguration.GetString()));
  }

  return true;
}

bool FolderDynamic::Load( picojson::object& entryObject )
{
  FilesFolder::Load( entryObject );

  m_csConfiguration = StringUtils::FromUtf8( picojson::getString( entryObject, "configuration", "" )).c_str();

  return true;
}

BOOL FolderDynamic::Edit( DWORD l_dwordValue )
{
  BOOL result = FALSE;
  CEDialog* lp_ceDialog = NULL;
  if ( l_dwordValue == 0 )
  {
    lp_ceDialog = new FolderDialog( this );
  }
  else if ( l_dwordValue == 1 )
  {
    lp_ceDialog = new FolderDynamicDialog( this );
  }
  if ( lp_ceDialog != NULL )
  {
    if ( lp_ceDialog->DoModal() == IDOK )
    {
      result = TRUE;
    }
    delete lp_ceDialog;
    Calculate();
  }
  return result;
}

LPCTSTR FolderDynamic::GetAlias()
{
  CTime l_mfcTime;
  CString l_csConfiguration;
  l_mfcTime = CTime::GetCurrentTime();
  m_csAlias = m_csDescription;
  CEHelper::CompleteSlash( &m_csAlias );
  l_csConfiguration = l_mfcTime.Format( m_csConfiguration );
  CEFile::ReplaceBadSymbols( &l_csConfiguration );
  m_csAlias += l_csConfiguration;
  return Entry::GetAlias();
}
