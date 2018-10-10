// Document modified at : Tuesday, February 06, 2007 08:39:01 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CESettingsInterface.h: interface for the CESettingsInterface class.
#pragma once

#include "CESettings.h"

class CESettingsInterface : public CESettings
{
public:
  CESettingsInterface();
  virtual ~CESettingsInterface();

  virtual BOOL SaveSettings();
  virtual BOOL LoadSettings();

  CString m_csLanguage;
  BOOL m_boolListCtrlGrid;
  BOOL m_boolRunMinimised;
  BOOL m_boolAskForExit;
  BOOL m_boolStartUp;
  BOOL m_boolSystemTray;
  BOOL m_boolSimpleScheduleCreation;

  BOOL m_boolCheckForUpdates;

  LOGFONT    m_stFontStyleText;

};
