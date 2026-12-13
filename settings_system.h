// Document modified at : Sunday, April 25, 2010 8:18:40 PM , by user : Pavel Sokolov , from computer : CREA7OR
// settings_system.h: interface for the CESettingsSystem class.
#pragma once

#include "settings.h"
#include <atomic>

class CESettingsSystem : public CESettings
{
public:
  CESettingsSystem();
  virtual ~CESettingsSystem();

  virtual BOOL SaveSettings();
  virtual BOOL LoadSettings();

  BOOL checkFoldersSize;
  BOOL entriesInLog;
  std::atomic<BOOL> beepOnErrors;
  std::atomic<BOOL> beepOnSpeaker;
  std::atomic<BOOL> includeCopiedFilesInLog{ FALSE };

  DWORD m_dwordBuild;
  DWORD m_dwordCheckedTime;
  DWORD m_dwordAppBuild;
  DWORD m_dwordCheckedBuild;

  CString m_csUpdateSavePath;

};
