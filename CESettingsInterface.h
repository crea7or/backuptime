// Document modified at : Tuesday, February 06, 2007 08:39:01 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CESettingsInterface.h: interface for the CESettingsInterface class.
#pragma once

#include "CESettings.h"

class CESettingsInterface : public CESettings {
 public:

  CESettingsInterface();
  virtual ~CESettingsInterface();

  virtual BOOL SaveSettings();
  virtual BOOL LoadSettings();

  CString m_csLanguage;
  BOOL listCtrlGrid;
  BOOL runMinimized;
  BOOL askBeforeExit;
  BOOL startAtBoot;
  BOOL systemTrayIcon;
  BOOL checkForUpdates;
  LOGFONT m_stFontStyleText;

 protected:

  virtual BOOL SetStartupRegistration(BOOL enabled);
  HKEY StartupRegistryRoot() const;
};
