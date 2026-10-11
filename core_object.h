// Document modified at : Saturday, March 20, 2010 5:28:18 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CECore.h: interface for the CECore class.
#pragma once

#include <mutex>
#include <set>
#include <string>

#include "CESettingsInterface.h"
#include "CESettingsRunTime.h"
#include "CESettingsSystem.h"
#include "CESettingsWindows.h"
#include "actions_container.h"
#include "images.h"
#include "jobs_container.h"
#include "languages_container.h"
#include "messages_container.h"
#include "schedules_container.h"

class CoreObject {
 public:

  CoreObject();
  ~CoreObject();

  BOOL Start();
  BOOL SaveSettings();

  LPLANGUAGESCONTAINER GetLanguage() {
    return &m_ceLanguagesContainer;
  };

  LPACTIONSCONTAINER GetActions() {
    return actions_.get();
  };

  LPEVENTSCONTAINER GetEvents() {
    return events_.get();
  };

  LPSCHEDULESCONTAINER GetSchedules() {
    return schedules_.get();
  };

  LPMESSAGESCONTAINER GetMessages() {
    return messages_.get();
  };

  BOOL SerializeContainer(LPCWSTR lp_strFilename, LPABSTRACTCONTAINER containerPtr, BOOL l_boolStore = TRUE);

  LPIMAGES GetImages() {
    return &m_ceImages;
  };

  HICON GetMainIcon() {
    return GetImages()->GetIconMain();
  };

  CESettingsRunTime* GetRunTimeSet() {
    return &m_ceSettingsRunTime;
  };

  CESettingsInterface* GetInterfaceSet() {
    return &m_ceSettingsInterface;
  };

  CESettingsSystem* GetSystemSet() {
    return &m_ceSettingsSystem;
  };

  CESettingsWindows* GetWindowsSet() {
    return &m_ceSettingsWindows;
  };

  int GetActiveWorksCount() {
    return jobsContainer.GetSize();
  };

  LPJOBSCONTAINER GetJobs() {
    return &jobsContainer;
  };

 protected:

  CESettingsWindows m_ceSettingsWindows;
  CESettingsRunTime m_ceSettingsRunTime;
  CESettingsInterface m_ceSettingsInterface;
  CESettingsSystem m_ceSettingsSystem;

  Images m_ceImages;
  LanguagesContainer m_ceLanguagesContainer;

  std::unique_ptr<SchedulesContainer> schedules_;
  std::unique_ptr<ActionsContainer> actions_;
  std::unique_ptr<EventsContainer> events_;
  std::unique_ptr<MessagesContainer> messages_;

  JobsContainer jobsContainer;
  std::mutex persistence_mutex_;
  std::set<std::wstring> failed_load_paths_;
};

typedef CoreObject* LPCORE;
