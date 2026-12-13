// Document modified at : Thursday, April 20, 2017 3:45:42 AM , by user : Pavel , from computer : CREA7OR
// settings_run_time.h: interface for the CESettingsRunTime class.
#pragma once

#include "settings.h"
#include <atomic>

class CESettingsRunTime : public CESettings
{
public:
  CESettingsRunTime();
  virtual ~CESettingsRunTime();

  virtual BOOL SaveSettings();
  virtual BOOL LoadSettings();

  //RunTime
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
  std::atomic<BOOL> m_boolSilentForShutdown{ FALSE };
  //BOOL m_boolWindows8andLater;

protected:

  BOOL CreateFoldersDebug();
  BOOL CreateFoldersRetail();

};
