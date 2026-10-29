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
  mp_ceMessages = new MessagesContainer;
  mp_ceActions = new ActionsContainer;
  mp_ceEvents = new EventsContainer;
  mp_ceSchedules = new SchedulesContainer;
  mp_ceRunner = new ScheduleRunner( mp_ceSchedules );
}

CoreObject::~CoreObject()
{
  delete mp_ceRunner;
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
  SerializeContainer(_T("messages"), GetMessages(), TRUE);
  SerializeContainer(_T("schedules"), GetSchedules(), TRUE);
  return result;
}

BOOL CoreObject::Start()
{
  BOOL result = FALSE;
  // Settings loading
  m_ceSettingsInterface.LoadSettings();
  m_ceSettingsSystem.LoadSettings();
  m_ceSettingsWindows.LoadSettings();

  if (!m_ceSettingsRunTime.LoadSettings())
  {
    return FALSE;
  }

  CString l_csMessage;
  CStringArray l_csaArray;
  m_ceLanguagesContainer.GetLanguagesList();
  m_ceLanguagesContainer.GetNames(&l_csaArray);
  if (l_csaArray.GetSize() > 0)
  {
    if (GetLanguage()->ActivateLanguage(m_ceSettingsInterface.m_csLanguage))
    {
      result = TRUE;
    }
    else
    {
      if (GetLanguage()->ActivateLanguage(l_csaArray[0]))
      {
        result = TRUE;
      }
      else
      {
        AfxMessageBox(_T("Can not activate language"));
        return FALSE;
      }
    }
  }
  else
  {
    AfxMessageBox(_T("No Languages found"));
    return FALSE;
  }

  // create actions source container
  LPACTION lp_ceAction;
  lp_ceAction = new ActionCopy;
  GetActions()->AddEntry(lp_ceAction);
  lp_ceAction = new ActionSync;
  GetActions()->AddEntry(lp_ceAction);
  lp_ceAction = new Action7zip;
  GetActions()->AddEntry(lp_ceAction);
  lp_ceAction = new ActionExecute;
  GetActions()->AddEntry(lp_ceAction);
  lp_ceAction = new ActionShowMessage;
  GetActions()->AddEntry(lp_ceAction);
  lp_ceAction = new ActionPlaySound;
  GetActions()->AddEntry(lp_ceAction);
  lp_ceAction = new ActionPause;
  GetActions()->AddEntry(lp_ceAction);
  lp_ceAction = new ActionDelete;
  GetActions()->AddEntry(lp_ceAction);
  if (Core()->GetRunTimeSet()->m_boolPrivelegiesForShutdown)
  {
    lp_ceAction = new ActionPower;
    GetActions()->AddEntry(lp_ceAction);
  }

  // create events source container
  LPEVENT lp_ceEvent;
  lp_ceEvent = new EventTime();
  GetEvents()->AddEntry(lp_ceEvent);
  lp_ceEvent = new EventDevice();
  GetEvents()->AddEntry(lp_ceEvent);
  // ystem event is not yet ready
  //lp_ceEvent = new EventSystem();
  //GetEvents()->AddEntry( lp_ceEvent );

  // Items loading
  SerializeContainer(L"messages", GetMessages(), FALSE);
  SerializeContainer(L"schedules", GetSchedules(), FALSE);

  return result;
}

BOOL CoreObject::SerializeContainer(LPCWSTR lp_strFilename, LPABSTRACTCONTAINER containerPtr, BOOL l_boolStore)
{
  BOOL result = FALSE;
  CString l_csFilePath, l_csOldFilePath, l_csNewFilePath;
  l_csFilePath = Core()->GetRunTimeSet()->m_csUserDataFolder;
  CEHelper::CompleteSlash(&l_csFilePath);
  l_csFilePath += lp_strFilename;

  l_csOldFilePath = l_csFilePath;
  l_csOldFilePath += L".BackUpTime";

  l_csNewFilePath = l_csFilePath;
  l_csNewFilePath += L".json";
  l_csNewFilePath = l_csNewFilePath.MakeLower();

  picojson::value json_obj;
  json_obj.set<picojson::object>(picojson::object());

  if (l_boolStore)
  {
    containerPtr->Save(json_obj.get<picojson::object>(), "schedules");
    // Write a complete copy first and swap it in: a crash or a full disk while writing
    // must leave the previous file intact instead of a truncated one.
    CString temporaryPath = l_csNewFilePath + L".tmp";
    HANDLE file = CreateFile(temporaryPath.GetString(), GENERIC_READ | GENERIC_WRITE, 0, NULL, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file != INVALID_HANDLE_VALUE)
    {
      DWORD written = 0;
      std::string jsonString(json_obj.serialize());
      result = WriteFile(file, jsonString.c_str(), DWORD(jsonString.size()), &written, NULL) && written == jsonString.size() &&
               FlushFileBuffers(file);
      CloseHandle(file);
      result = result && MoveFileEx(temporaryPath.GetString(), l_csNewFilePath.GetString(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
      if (!result)
      {
        DeleteFile(temporaryPath.GetString());
      }
    }
  }
  else
  {
    HANDLE file = CreateFile(l_csNewFilePath.GetString(), GENERIC_READ, FILE_SHARE_READ, NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, NULL);
    if (file != INVALID_HANDLE_VALUE)
    {
      LARGE_INTEGER fileSize = {0};
      if (GetFileSizeEx(file, &fileSize) && fileSize.QuadPart < 0x40000000)
      {
        std::string jsonString((size_t)fileSize.QuadPart, 0);
        DWORD readed = 0;
        if (jsonString.empty() || (ReadFile(file, &jsonString[0], DWORD(jsonString.size()), &readed, NULL) && readed == jsonString.size()))
        {
          // process json
          picojson::value json;
          std::string err = picojson::parse(json, jsonString);
          if (err.empty() && json.is<picojson::object>())
          {
            // entries that cannot be restored are dropped one by one; say so
            if (!containerPtr->Load(json.get<picojson::object>(), "schedules"))
            {
              Core()->GetMessages()->AddMessage(CString(l_csNewFilePath) + L": some entries could not be restored and were left out", MICON_WARNING);
            }
            result = TRUE;
          }
        }
      }
      CloseHandle(file);
      if (!result)
      {
        // The next save would replace the file with an empty list; keep the original
        // for the user to recover and tell them where it is.
        CString keptPath = l_csNewFilePath + L".unreadable";
        if (MoveFileEx(l_csNewFilePath.GetString(), keptPath.GetString(), MOVEFILE_REPLACE_EXISTING))
        {
          Core()->GetMessages()->AddMessage(CString(l_csNewFilePath) + L" could not be read; it was kept as " + keptPath, MICON_ERROR);
        }
      }
    }
  }
  return result;
}

