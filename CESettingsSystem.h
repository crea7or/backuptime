// Document modified at : Sunday, April 25, 2010 8:18:40 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CESettingsSystem.h: interface for the CESettingsSystem class.
#pragma once

#include "CESettings.h"

class CESettingsSystem : public CESettings
{
public:
  CESettingsSystem();
  virtual ~CESettingsSystem();

  virtual BOOL SaveSettings();
  virtual BOOL LoadSettings();

  BOOL m_boolCheckFoldersSize;
  BOOL m_intEntriesInTheLog;
  //	BOOL m_boolSystemCopy;
  BOOL m_boolBeepOnError;
  BOOL m_boolBeepOnSpeaker;
  BOOL m_boolIncludeCopiedFilesInLog;

  DWORD m_dwordBuild;
  DWORD m_dwordCheckedTime;
  DWORD m_dwordAppBuild;
  DWORD m_dwordCheckedBuild;

  //	DWORD m_dwordMemoryToCopy;

  CString m_csUpdateSavePath;

};
