// Document modified at : Thursday, April 20, 2017 3:45:42 AM , by user : Pavel , from computer : CREA7OR
// CESettingsRunTime.h: interface for the CESettingsRunTime class.
#pragma once

#include "CESettings.h"

class CESettingsRunTime : public CESettings {
 public:

  CESettingsRunTime();
  ~CESettingsRunTime() override;

  BOOL SaveSettings() override;
  BOOL LoadSettings() override;

  // RunTime
  OSVERSIONINFO os_version_info_;
  BOOL system_nt_;
  CFont* dialog_font_;
  CString application_path_;
  CString computer_name_;
  CString user_name_;
  CString user_data_folder_;
  HWND system_tray_wnd_;
  CString executable_path_;
  CString my_documents_path_;
  BOOL shutdown_privilege_available_;
  BOOL shutdown_in_progress_;
  bool client_only_ = false;
  // BOOL m_boolWindows8andLater;

 protected:

  virtual HRESULT ReadKnownFolder(int folder, CString* path);
  virtual BOOL EnableShutdownPrivilege();

  BOOL CreateFoldersDebug();
  BOOL CreateFoldersRetail();
};
