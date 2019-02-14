// Document modified at : Sunday, January 24, 2010 4:12:19 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"
#include "folder_custom.h"
#include "folder_custom_dialog.h"
#include "folder_dialog.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

FolderCustom::FolderCustom()
{
  m_enType = TYPE_FOLDER_CUSTOM;
  customType = CUSTOM_FOLDER_TYPE::ENVIRONMENT;
  m_byteHkey = 0;
}

FolderCustom::~FolderCustom()
{}

LPENTRY FolderCustom::GetNewCopy()
{
  LPFOLDERCUSTOM entryPtr = new FolderCustom;
  *entryPtr = *this;
  return entryPtr;
}

int FolderCustom::GetImage()
{
  return ICON_FOLDER_CUSTOM;
}

CUSTOM_FOLDER_TYPE FolderCustom::GetCustomType() const
{
  return customType;
}

void FolderCustom::SetCustomType( const CUSTOM_FOLDER_TYPE type )
{
  customType = type;
}

BYTE FolderCustom::GetHkey() const
{
  return m_byteHkey;
}

void FolderCustom::SetHkey( BYTE l_byteHkey )
{
  m_byteHkey = l_byteHkey;
}

bool FolderCustom::Save( picojson::object& entryObject )
{
  FolderDynamic::Save( entryObject );

  entryObject[ "custom_type" ] = picojson::value( ( int64_t )customType );
  if ( customType == CUSTOM_FOLDER_TYPE::REGISTRY )
  {
    entryObject[ "hkey" ] = picojson::value( ( int64_t )m_byteHkey );
  }

  return true;
}

bool FolderCustom::Load( picojson::object& entryObject )
{
  FolderDynamic::Load( entryObject );

  customType = ( CUSTOM_FOLDER_TYPE )picojson::getInt64( entryObject, "custom_type", 0 );
  if ( customType == CUSTOM_FOLDER_TYPE::REGISTRY )
  {
    m_byteHkey = ( BYTE ) picojson::getInt64( entryObject, "custom_type", 0 );
  }

  return true;
}

BOOL FolderCustom::Edit( DWORD l_dwordValue )
{
  BOOL result = FALSE;
  CEDialog* lp_ceDialog = NULL;
  if ( l_dwordValue == 0 )
  {
    lp_ceDialog = new FolderDialog( this );
  }
  else if ( l_dwordValue == 1 )
  {
    lp_ceDialog = new FolderCustomDialog( this );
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

LPCTSTR FolderCustom::GetAlias()
{
  m_csAlias = MakePreview( customType, m_csDescription, m_csConfiguration, m_byteHkey );
  return Entry::GetAlias();
}

CString FolderCustom::MakePreview( CUSTOM_FOLDER_TYPE customType, LPCWSTR descriptionPtr, LPCWSTR configurationPtr, BYTE hkeyValue )
{
  CString result;
  wchar_t envValue[ 1024 ];
  DWORD envValueSize = sizeof( envValue );
  memset( envValue, 0, envValueSize );

  if ( customType == CUSTOM_FOLDER_TYPE::REGISTRY )
  {
    HKEY hkeyRoot;
    HKEY hkeyValueKey;
    switch ( hkeyValue )
    {
      case 1:
        hkeyRoot = HKEY_LOCAL_MACHINE;
        break;
      case 2:
        hkeyRoot = HKEY_CLASSES_ROOT;
        break;
      default:
        hkeyRoot = HKEY_CURRENT_USER;
        break;

    };
    if ( RegOpenKeyEx( hkeyRoot, configurationPtr, 0, KEY_QUERY_VALUE, &hkeyValueKey ) == ERROR_SUCCESS )
    {
      RegQueryValueEx( hkeyValueKey, descriptionPtr, NULL, NULL, LPBYTE( envValue ), &envValueSize );
      RegCloseKey( hkeyValueKey );
    }
    result = envValue;
  }
  else if ( customType == CUSTOM_FOLDER_TYPE::ENVIRONMENT )
  {
     ExpandEnvironmentStrings( configurationPtr, envValue, envValueSize );
     result = envValue;
  }
  else if ( customType == CUSTOM_FOLDER_TYPE::EVENT_RESULT )
  {
    result = L"EVENT_RESULT\\";
    result += configurationPtr;
  }

  return result;
}
