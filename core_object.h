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
#include "file_operations.h"
#include "images.h"
#include "jobs_container.h"
#include "languages_container.h"
#include "messages_container.h"
#include "schedules_container.h"

class CoreObject {
 public:

  CoreObject();
  virtual ~CoreObject();

  BOOL Start();
  BOOL SaveSettings();

  void SetClientOnly(bool enabled = true) {
    client_only_ = enabled;
  }

  bool ClientOnly() const {
    return client_only_;
  }

  LanguagesContainerPointer GetLanguage() {
    return &languages_container_;
  };

  ActionsContainerPointer GetActions() {
    return actions_.get();
  };

  EventsContainerPointer GetEvents() {
    return events_.get();
  };

  SchedulesContainerPointer GetSchedules() {
    return schedules_.get();
  };

  MessagesContainerPointer GetMessages() {
    return messages_.get();
  };

  BOOL SerializeContainer(LPCWSTR filename, AbstractContainerPointer container, BOOL store = TRUE);

  ImagesPointer GetImages() {
    return &images_;
  };

  HICON GetMainIcon() {
    return GetImages()->GetIconMain();
  };

  CESettingsRunTime* GetRunTimeSet() {
    return &runtime_settings_;
  };

  CESettingsInterface* GetInterfaceSet() {
    return &interface_settings_;
  };

  CESettingsSystem* GetSystemSet() {
    return &system_settings_;
  };

  CESettingsWindows* GetWindowsSet() {
    return &window_settings_;
  };

  int GetActiveWorksCount() {
    return jobs_.GetSize();
  };

  JobsContainerPointer GetJobs() {
    return &jobs_;
  };

 protected:

  virtual BOOL LoadRuntimeSettings();
  virtual BOOL SaveProfileSettings();
  virtual void StartupError(LPCWSTR message);

  bool WriteJsonFile(const CString& path, const std::string& contents);
  virtual BOOL WritePersistence(HANDLE file, const void* data, DWORD size, DWORD* written);
  virtual BOOL FlushPersistence(HANDLE file);
  virtual BOOL ClosePersistence(HANDLE file);

  virtual void OnPersistenceCheckpoint(file_ops::Checkpoint, const std::wstring&) {
  }

  CESettingsWindows window_settings_;
  CESettingsRunTime runtime_settings_;
  CESettingsInterface interface_settings_;
  CESettingsSystem system_settings_;

  Images images_;
  LanguagesContainer languages_container_;

  std::unique_ptr<SchedulesContainer> schedules_;
  std::unique_ptr<ActionsContainer> actions_;
  std::unique_ptr<EventsContainer> events_;
  std::unique_ptr<MessagesContainer> messages_;

  JobsContainer jobs_;
  std::mutex persistence_mutex_;
  std::set<std::wstring> failed_load_paths_;
  bool client_only_ = false;
};

using CoreObjectPointer = CoreObject*;
