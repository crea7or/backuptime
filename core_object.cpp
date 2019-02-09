// Document modified at : Friday, May 14, 2010 3:21:04 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CECore.cpp: implementation of the CECore class.
#include "stdafx.h"
#include "resource.h"
#include "core_object.h"

#include "event_time.h"
#include "event_device.h"
#include "event_system.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CoreObject::CoreObject()
{
  mp_ceMessages = new CEMessagesContainer;
  mp_ceActions = new CEActionsContainer;
  mp_ceEvents = new EventsContainer;
  mp_ceSchedules = new SchedulesContainer;
}

CoreObject::~CoreObject()
{
  delete mp_ceSchedules;
  delete mp_ceActions;
  delete mp_ceMessages;
  delete mp_ceEvents;
}

BOOL CoreObject::SaveSettings()
{
  BOOL result = FALSE;

  m_ceSettingsInterface.SaveSettings();
  m_ceSettingsSystem.SaveSettings();
  m_ceSettingsWindows.SaveSettings();
  SerializeContainer( _T( "messages" ), GetMessages(), TRUE );
  SerializeContainer( _T( "schedules" ), GetSchedules(), TRUE );
  return result;
}

BOOL CoreObject::Start()
{
  BOOL result = FALSE;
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
      result = TRUE;
    }
    else
    {
      if ( GetLanguage()->ActivateLanguage( l_csaArray[ 0 ] ))
      {
        result = TRUE;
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

  // create actions source container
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

  // create events source container
  LPEVENT lp_ceEvent;
  lp_ceEvent = new EventTime();
  GetEvents()->AddEntry( lp_ceEvent );
  lp_ceEvent = new EventDevice();
  GetEvents()->AddEntry( lp_ceEvent );
  // ystem event is not yet ready
  //lp_ceEvent = new EventSystem();
  //GetEvents()->AddEntry( lp_ceEvent );

  // Items loading
  SerializeContainer( L"messages", GetMessages(), FALSE );
  SerializeContainer( L"schedules", GetSchedules(), FALSE );

  return result;
}

BOOL CoreObject::SerializeContainer( LPCTSTR lp_strFilename, LPABSTRACTCONTAINER lp_ceContainer, BOOL l_boolStore )
{
  BOOL result = FALSE;
  CString l_csFilePath, l_csOldFilePath, l_csNewFilePath;
  l_csFilePath = Core()->GetRunTimeSet()->m_csUserDataFolder;
  CEHelper::CompleteSlash( &l_csFilePath );
  l_csFilePath += lp_strFilename;

  l_csOldFilePath = l_csFilePath;
  l_csOldFilePath += L".BackUpTime";

  // check for migration on load only
  if ( PathFileExists( l_csOldFilePath.GetBuffer()) && l_boolStore == FALSE )
  {
    try
    {
      CFile l_mfcFileStore;
      if ( l_mfcFileStore.Open( l_csOldFilePath, CFile::modeRead | CFile::modeCreate | CFile::modeNoTruncate | CFile::shareExclusive ))
      {
        if ( l_mfcFileStore.GetLength() > 2 )
        {
          CArchive l_mfcArchive( &l_mfcFileStore, CArchive::load );
          lp_ceContainer->Serialize( &l_mfcArchive );
          l_mfcArchive.Close();
        }
        result = TRUE;
        l_mfcFileStore.Close();
      }
    }
    catch ( CFileException& e )
    {
      Core()->GetLanguage()->Warning( 0x1B, l_csOldFilePath );
    }

    // disable further migrations
    CString l_csDisabledFilePath( l_csOldFilePath );
    l_csDisabledFilePath += L".old";
    MoveFile( l_csOldFilePath.GetBuffer(), l_csDisabledFilePath.GetBuffer());
  }
  else
  {
    l_csNewFilePath = l_csFilePath;
    l_csNewFilePath += L".json";
    l_csNewFilePath = l_csNewFilePath.MakeLower();

    picojson::value json;
    json.set<picojson::object>( picojson::object());

    if ( l_boolStore )
    {
      lp_ceContainer->Save( json.get<picojson::object>(), "schedules" );
      HANDLE file = CreateFile( l_csNewFilePath.GetString(), GENERIC_READ | GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL );
      if ( file != INVALID_HANDLE_VALUE )
      {
        DWORD written = 0;
        std::string jsonString( json.serialize());
        result = ( WriteFile( file, jsonString.c_str(), jsonString.size(), &written, NULL ) && written == jsonString.size());
        CloseHandle( file );
      }
    }
    else
    {
      HANDLE file = CreateFile( l_csNewFilePath.GetString(), GENERIC_READ, 0, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL );
      if ( file != INVALID_HANDLE_VALUE )
      {
        LARGE_INTEGER fileSize = { 0 };
        if ( GetFileSizeEx( file, &fileSize ))
        {
          std::string jsonString(( size_t )fileSize.LowPart, 0 );
          DWORD readed = 0;
          if ( ReadFile( file, &jsonString[ 0 ], jsonString.size(), &readed, NULL ) && readed == jsonString.size())
          {
            // process json
            picojson::value json;
            std::string err = picojson::parse( json, jsonString );
            if ( err.empty() && json.is<picojson::object>())
            {
              lp_ceContainer->Load( json.get<picojson::object>(), "schedules" );
              result = TRUE;
            }
          }
        }
        CloseHandle( file );
      }
    }
  }
  return result;
}

