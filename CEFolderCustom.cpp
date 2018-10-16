// Document modified at : Sunday, January 24, 2010 4:12:19 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEFolderCustom.cpp: implementation of the CEFolderCustom class.
#include "stdafx.h"
#include "CEFolderCustom.h"
#include "CEFolderCustomDlg.h"
#include "CEFolderDlg.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEFolderCustom::CEFolderCustom()
{
  m_enType = TYPE_FOLDER_CUSTOM;
  m_boolRegMode = FALSE;
  m_byteHkey = 0;
}

CEFolderCustom::~CEFolderCustom()
{}

CEFolderCustom& CEFolderCustom::operator=( const CEFolderCustom& l_ceEntry )
{
  CEFolderDynamic::operator = ( l_ceEntry );
  m_boolRegMode = l_ceEntry.m_boolRegMode;
  m_byteHkey = l_ceEntry.m_byteHkey;
  return *this;
}

CEFolderCustom::CEFolderCustom( const CEFolderCustom &l_ceEntry )
{
  *this = l_ceEntry;
}

LPENTRY CEFolderCustom::GetNewCopy()
{
  LPFOLDERCUSTOM lp_ceEntry = new CEFolderCustom;
  *lp_ceEntry = *this;
  return lp_ceEntry;
}

BOOL CEFolderCustom::Serialize( CArchive* lp_mfcArchive )
{
  BOOL l_boolResult = TRUE;
  l_boolResult = CEFolderDynamic::Serialize( lp_mfcArchive );
  if ( lp_mfcArchive->IsStoring() )
  {
    *lp_mfcArchive << m_boolRegMode;
    *lp_mfcArchive << m_byteHkey;
  }
  else
  {
    *lp_mfcArchive >> m_boolRegMode;
    *lp_mfcArchive >> m_byteHkey;
  }
  return l_boolResult;
}

bool CEFolderCustom::Save( picojson::object& entryObject )
{
  CEFolderDynamic::Save( entryObject );

  entryObject[ "hkey" ] = picojson::value( ( int64_t )m_byteHkey );
  entryObject[ "registry_mode" ] = picojson::value( m_boolRegMode ? true : false );

  return true;
}

bool CEFolderCustom::Load( picojson::object& entryObject )
{
  CEFolderDynamic::Load( entryObject );

  m_byteHkey = ( BYTE )picojson::getInt64( entryObject, "hkey", 0 );
  m_boolRegMode = ( BOOL )picojson::getBool( entryObject, "registry_mode", false );

  return true;
}


BOOL CEFolderCustom::Edit( DWORD l_dwordValue )
{
  BOOL l_boolResult = FALSE;
  CEDialog* lp_ceDialog = NULL;
  if ( l_dwordValue == 0 )
  {
    lp_ceDialog = new CEFolderDlg( this );
  }
  else if ( l_dwordValue == 1 )
  {
    lp_ceDialog = new CEFolderCustomDlg( this );
  }
  if ( lp_ceDialog != NULL )
  {
    if ( lp_ceDialog->DoModal() == IDOK )
    {
      l_boolResult = TRUE;
    }
    delete lp_ceDialog;
    Calculate();
  }
  return l_boolResult;
}


LPCTSTR CEFolderCustom::GetAlias()
{
  MakePreview( &m_csAlias, m_boolRegMode, m_csDescription, m_csConfiguration, m_byteHkey );
  return CEEntry::GetAlias();
}

void CEFolderCustom::MakePreview( LPSTRING lp_csString, BOOL l_boolRegMode, LPCTSTR lp_strDescription, LPCTSTR lp_strConfiguration, BYTE l_byteHkey )
{
  TCHAR l_tcharValue[ 1024 ];
  DWORD l_dwordValue = 1024;
  memset( l_tcharValue, 0, l_dwordValue );

  if ( l_boolRegMode )
  {
    HKEY l_hkRoot;
    HKEY l_hkKey;
    switch ( l_byteHkey )
    {
      case 1:
        l_hkRoot = HKEY_LOCAL_MACHINE;
        break;
      case 2:
        l_hkRoot = HKEY_CLASSES_ROOT;
        break;
      default:
        l_hkRoot = HKEY_CURRENT_USER;
        break;

    };
    if ( RegOpenKeyEx( l_hkRoot, lp_strConfiguration, 0, KEY_QUERY_VALUE, &l_hkKey ) == ERROR_SUCCESS )
    {
      RegQueryValueEx( l_hkKey, lp_strDescription, NULL, NULL, LPBYTE( l_tcharValue ), &l_dwordValue );
      RegCloseKey( l_hkKey );
    }
  }
  else
  {
    /*DWORD l_dwordVal = */
    ExpandEnvironmentStrings( lp_strConfiguration, l_tcharValue, l_dwordValue );
    //		l_csReturn = l_tcharValue;
  }
  *lp_csString = l_tcharValue;
}
