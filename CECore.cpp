// Document modified at : Friday, May 14, 2010 3:21:04 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CECore.cpp: implementation of the CECore class.
#include "stdafx.h"
#include "resource.h"
#include "CECore.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CECore::CECore()
{
  mp_ceMessages = new CEMessagesContainer;
  mp_ceActions = new CEActionsContainer;
  mp_ceSchedules = new CESchedulesContainer;
}

CECore::~CECore()
{
  delete mp_ceSchedules;
  delete mp_ceActions;
  delete mp_ceMessages;
}

BOOL CECore::SaveSettings()
{
  BOOL l_boolResult = FALSE;
  //	REG_CRYPT_BEGIN
  m_ceSettingsInterface.SaveSettings();
  //	REG_CRYPT_END
  m_ceSettingsSystem.SaveSettings();
  m_ceSettingsWindows.SaveSettings();
  SerializeContainer( _T( "Messages.BackUpTime" ), GetMessages(), TRUE );
  SerializeContainer( _T( "Schedules.BackUpTime" ), GetSchedules(), TRUE );
  return l_boolResult;
}

BOOL CECore::Start()
{
  BOOL l_boolResult = FALSE;
  // Settings loading
  m_ceSettingsInterface.LoadSettings();
  m_ceSettingsSystem.LoadSettings();
  m_ceSettingsWindows.LoadSettings();

  if ( !m_ceSettingsRunTime.LoadSettings())
  {
    return FALSE;
  }

  CString l_csMessage;
  CStringArray l_csaArray;
  m_ceLanguagesContainer.GetLanguagesList();
  m_ceLanguagesContainer.GetNames( &l_csaArray );
  if ( l_csaArray.GetSize() > 0 )
  {
    if ( GetLanguage()->ActivateLanguage( m_ceSettingsInterface.m_csLanguage ))
    {
      l_boolResult = TRUE;
    }
    else
    {
      if ( GetLanguage()->ActivateLanguage( l_csaArray[ 0 ] ))
      {
        l_boolResult = TRUE;
      }
      else
      {
        AfxMessageBox( _T( "Can not activate language" ));
        return FALSE;
      }
    }
  }
  else
  {
    AfxMessageBox( _T( "No Languages found" ));
    return FALSE;
  }

  // Create Actions
  LPACTION lp_ceAction;
  lp_ceAction = new CEActionCopy;
  GetActions()->AddEntry( lp_ceAction );
  lp_ceAction = new CEAction7Zip;
  GetActions()->AddEntry( lp_ceAction );
  lp_ceAction = new CEActionExecute;
  GetActions()->AddEntry( lp_ceAction );
  lp_ceAction = new CEActionShowMessage;
  GetActions()->AddEntry( lp_ceAction );
  lp_ceAction = new CEActionPlaySound;
  GetActions()->AddEntry( lp_ceAction );
  lp_ceAction = new CEActionPause;
  GetActions()->AddEntry( lp_ceAction );
  lp_ceAction = new CEActionDelete;
  GetActions()->AddEntry( lp_ceAction );
  if ( Core()->GetRunTimeSet()->m_boolPrivelegiesForShutdown )
  {
    lp_ceAction = new CEActionPower;
    GetActions()->AddEntry( lp_ceAction );
  }

  // Items loading
  SerializeContainer( _T( "Messages.BackUpTime" ), GetMessages(), FALSE );
  SerializeContainer( _T( "Schedules.BackUpTime" ), GetSchedules(), FALSE );

  return l_boolResult;
}

BOOL CECore::SerializeContainer( LPCTSTR lp_strFilename, LPABSTRACTCONTAINER lp_ceContainer, BOOL l_boolStore )
{
  BOOL l_boolResult = FALSE;
  CString l_csFilePath;
  l_csFilePath = Core()->GetRunTimeSet()->m_csUserDataFolder;
  CEHelper::CompleteSlash( &l_csFilePath );
  l_csFilePath += lp_strFilename;
  try
  {
    CFile l_mfcFileStore;
    if ( l_boolStore )
    {
      if ( l_mfcFileStore.Open( l_csFilePath, CFile::modeWrite | CFile::modeCreate | CFile::shareExclusive ))
      {
        CArchive l_mfcArchive( &l_mfcFileStore, CArchive::store );
        lp_ceContainer->Serialize( &l_mfcArchive );
        l_mfcArchive.Close();
        l_boolResult = TRUE;
      }
    }
    else
    {
      if ( l_mfcFileStore.Open( l_csFilePath, CFile::modeRead | CFile::modeCreate | CFile::modeNoTruncate | CFile::shareExclusive ))
      {
        if ( l_mfcFileStore.GetLength() > 2 )
        {
          CArchive l_mfcArchive( &l_mfcFileStore, CArchive::load );
          lp_ceContainer->Serialize( &l_mfcArchive );
          l_mfcArchive.Close();
        }
        l_boolResult = TRUE;
      }
    }
    l_mfcFileStore.Close();
  }
  catch ( CFileException pp )
  {
    Core()->GetLanguage()->Warning( 0x1B, l_csFilePath );
  }


  return l_boolResult;
}

