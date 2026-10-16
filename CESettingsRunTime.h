// Document modified at : Thursday, April 20, 2017 3:45:42 AM , by user : Pavel , from computer : CREA7OR
// CESettingsRunTime.h: interface for the CESettingsRunTime class.
#pragma once

#include "CESettings.h"

class CESettingsRunTime : public CESettings {
 public:

  CESettingsRunTime();
  virtual ~CESettingsRunTime();

  virtual BOOL SaveSettings();
  virtual BOOL LoadSettings();

  // RunTime
  OSVERSIONINFO m_stOSVersionInfo;
  BOOL m_boolSystemNT;
  CFont* mp_cDialogFont;
  CString m_csAppPath;
  CString m_csComputerName;
  CString m_csUserName;
  CString m_csUserDataFolder;
  HWND m_hSystemTrayWnd;
  CString m_csExePath;
  CString m_csMyDocumentsPath;
  BOOL m_boolPrivelegiesForShutdown;
  BOOL m_boolSilentForShutdown;
  bool client_only = false;
  // BOOL m_boolWindows8andLater;

 protected:

  virtual HRESULT ReadKnownFolder(int folder, CString* path);
  virtual BOOL EnableShutdownPrivilege();

  BOOL CreateFoldersDebug();
  BOOL CreateFoldersRetail();
};
