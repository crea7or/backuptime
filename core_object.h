// Document modified at : Saturday, March 20, 2010 5:28:18 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CECore.h: interface for the CECore class.
#pragma once

#include "CEActionsContainer.h"
#include "schedules_container.h"
#include "CEMessagesContainer.h"
#include "CELanguagesContainer.h"
#include "CESettingsRunTime.h"
#include "CESettingsInterface.h"
#include "CESettingsSystem.h"
#include "CESettingsWindows.h"
#include "images.h"
#include "CEWorksContainer.h"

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

  BOOL SerializeContainer( LPCTSTR lp_strFilename, LPABSTRACTCONTAINER lp_ceContainer, BOOL l_boolStore = TRUE );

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
    return m_ceWorksArray.GetSize();
  };

  LPWORKSCONTAINER GetWorks()
  {
    return &m_ceWorksArray;
  };

protected:

  CESettingsWindows m_ceSettingsWindows;
  CESettingsRunTime m_ceSettingsRunTime;
  CESettingsInterface m_ceSettingsInterface;
  CESettingsSystem m_ceSettingsSystem;

  Images m_ceImages;
  CELanguagesContainer m_ceLanguagesContainer;

  LPSCHEDULESCONTAINER mp_ceSchedules;
  LPACTIONSCONTAINER mp_ceActions;
  LPEVENTSCONTAINER mp_ceEvents;
  LPMESSAGESCONTAINER mp_ceMessages;

  CEWorksContainer m_ceWorksArray;
};

typedef CoreObject* LPCORE;
