// Document modified at : Saturday, March 20, 2010 5:28:18 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CECore.h: interface for the CECore class.
#pragma once

#include "actions_container.h"
#include "schedules_container.h"
#include "messages_container.h"
#include "languages_container.h"
#include "settings_run_time.h"
#include "settings_interface.h"
#include "settings_system.h"
#include "settings_windows.h"
#include "schedule_runner.h"
#include "images.h"

class CoreObject
{
public:
  CoreObject();
  ~CoreObject();

  BOOL Start();
  BOOL SaveSettings();

  LPLANGUAGESCONTAINER GetLanguage()
  {
    return &m_ceLanguagesContainer;
  };

  LPACTIONSCONTAINER GetActions()
  {
    return mp_ceActions;
  };

  LPEVENTSCONTAINER GetEvents()
  {
    return mp_ceEvents;
  };

  LPSCHEDULESCONTAINER GetSchedules()
  {
    return mp_ceSchedules;
  };

  LPMESSAGESCONTAINER GetMessages()
  {
    return mp_ceMessages;
  };

  BOOL SerializeContainer( LPCWSTR lp_strFilename, LPABSTRACTCONTAINER containerPtr, BOOL l_boolStore = TRUE );

  LPIMAGES GetImages()
  {
    return &m_ceImages;
  };

  HICON GetMainIcon()
  {
    return GetImages()->GetIconMain();
  };

  CESettingsRunTime* GetRunTimeSet()
  {
    return &m_ceSettingsRunTime;
  };

  CESettingsInterface* GetInterfaceSet()
  {
    return &m_ceSettingsInterface;
  };

  CESettingsSystem* GetSystemSet()
  {
    return &m_ceSettingsSystem;
  };

  CESettingsWindows* GetWindowsSet()
  {
    return &m_ceSettingsWindows;
  };

  int GetActiveWorksCount()
  {
    return mp_ceRunner->GetRunningJobsCount();
  };

  ScheduleRunner* GetRunner()
  {
    return mp_ceRunner;
  };

protected:

  CESettingsWindows m_ceSettingsWindows;
  CESettingsRunTime m_ceSettingsRunTime;
  CESettingsInterface m_ceSettingsInterface;
  CESettingsSystem m_ceSettingsSystem;

  Images m_ceImages;
  LanguagesContainer m_ceLanguagesContainer;

  LPSCHEDULESCONTAINER mp_ceSchedules;
  LPACTIONSCONTAINER mp_ceActions;
  LPEVENTSCONTAINER mp_ceEvents;
  LPMESSAGESCONTAINER mp_ceMessages;

  ScheduleRunner* mp_ceRunner;
};

typedef CoreObject* LPCORE;
