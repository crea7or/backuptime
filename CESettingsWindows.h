// Document modified at : Friday, March 19, 2010 1:57:33 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CESettingsWindows.h: interface for the CESettingsWindows class.
#pragma once

#include "CESettings.h"

struct WINDOW_SETTINGS {
  int m_intXpos;
  int m_intYpos;
  int m_intXwidth;
  int m_intYheight;
  BYTE m_byteValid;
  BYTE m_byteIsMaximized;
  BYTE m_byteIsMinimized;
  BYTE m_byteReserved[32];
};

class CESettingsWindows : public CESettings {
 public:

  CESettingsWindows();
  virtual ~CESettingsWindows();

  virtual BOOL SaveSettings();
  virtual BOOL LoadSettings();

  WINDOW_SETTINGS m_stAddEntrys;
  WINDOW_SETTINGS m_stSchedulerEditor;
  WINDOW_SETTINGS m_stActionCopyEditor;
  WINDOW_SETTINGS sync_editor;
  WINDOW_SETTINGS m_stAction7ZipEditor;
  WINDOW_SETTINGS m_stActionDeleteEditor;
  WINDOW_SETTINGS m_stFolderEditor;
  WINDOW_SETTINGS m_stMessageEditor;
  WINDOW_SETTINGS m_stFolderDynamicEditor;
  WINDOW_SETTINGS m_stFolderCustomEditor;
  WINDOW_SETTINGS m_stMainWindow;
  WINDOW_SETTINGS m_stFtpSelectDlg;
};

typedef CESettingsWindows* LPSETTINGSWINDOWS;
