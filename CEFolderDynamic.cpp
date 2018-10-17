// Document modified at : Thursday, May 13, 2010 9:18:09 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEFolderDynamic.cpp: implementation of the CEFolderDynamic class.
#include "stdafx.h"
#include "CEFolderDynamic.h"
#include "CEFolderDynamicDlg.h"
#include "CEFolderDlg.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEFolderDynamic::CEFolderDynamic() : CEFolder( NULL )
{
  m_enType = TYPE_FOLDER_DYNAMIC;
}

CEFolderDynamic::~CEFolderDynamic()
{}

CEFolderDynamic& CEFolderDynamic::operator=( const CEFolderDynamic& l_ceEntry )
{
  CEFolder::operator = ( l_ceEntry );
  m_csConfiguration = l_ceEntry.m_csConfiguration;
  return *this;
}

LPENTRY CEFolderDynamic::GetNewCopy()
{
  LPFOLDERDYNAMIC lp_ceEntry = new CEFolderDynamic;
  *lp_ceEntry = *this;
  return lp_ceEntry;
}

int CEFolderDynamic::GetImage()
{
  return ICON_FOLDER_DYNAMIC;
}

CEFolderDynamic::CEFolderDynamic( const CEFolderDynamic &l_ceEntry )
{
  *this = l_ceEntry;
}

LPCTSTR CEFolderDynamic::GetConfiguration()
{
  return m_csConfiguration;
}

void CEFolderDynamic::SetConfiguration( LPCTSTR lp_strConfig )
{
  m_csConfiguration = lp_strConfig;
}

BOOL CEFolderDynamic::Serialize( CArchive* lp_mfcArchive )
{
  BOOL l_boolResult = TRUE;
  l_boolResult = CEFolder::Serialize( lp_mfcArchive );
  if ( lp_mfcArchive->IsStoring())
  {
    *lp_mfcArchive << m_csConfiguration;
  }
  else
  {
    *lp_mfcArchive >> m_csConfiguration;
  }
  return l_boolResult;
}

bool CEFolderDynamic::Save( picojson::object& entryObject )
{
  CEFolder::Save( entryObject );

  if ( m_csConfiguration.GetLength() )
  {
    entryObject[ "configuration" ] = picojson::value( StringUtils::ToUtf8( m_csConfiguration.GetString()));
  }

  return true;
}

bool CEFolderDynamic::Load( picojson::object& entryObject )
{
  CEFolder::Load( entryObject );

  m_csConfiguration = StringUtils::FromUtf8( picojson::getString( entryObject, "configuration", "" )).c_str();

  return true;
}

BOOL CEFolderDynamic::Edit( DWORD l_dwordValue )
{
  BOOL l_boolResult = FALSE;
  CEDialog* lp_ceDialog = NULL;
  if ( l_dwordValue == 0 )
  {
    lp_ceDialog = new CEFolderDlg( this );
  }
  else if ( l_dwordValue == 1 )
  {
    lp_ceDialog = new CEFolderDynamicDlg( this );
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

LPCTSTR CEFolderDynamic::GetAlias()
{
  CTime l_mfcTime;
  CString l_csConfiguration;
  l_mfcTime = CTime::GetCurrentTime();
  m_csAlias = m_csDescription;
  CEHelper::CompleteSlash( &m_csAlias );
  l_csConfiguration = l_mfcTime.Format( m_csConfiguration );
  CEFile::ReplaceBadSymbols( &l_csConfiguration );
  m_csAlias += l_csConfiguration;
  return CEEntry::GetAlias();
}