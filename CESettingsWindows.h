// Document modified at : Friday, March 19, 2010 1:57:33 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CESettingsWindows.h: interface for the CESettingsWindows class.
#pragma once

#include "CESettings.h"

struct WindowPlacement {
  int x;
  int y;
  int width;
  int height;
  BYTE valid;
  BYTE is_maximized;
  BYTE is_minimized;
  BYTE reserved[32];
};

class CESettingsWindows : public CESettings {
 public:

  CESettingsWindows();
  ~CESettingsWindows() override;

  BOOL SaveSettings() override;
  BOOL LoadSettings() override;

  WindowPlacement add_entries_;
  WindowPlacement scheduler_editor_;
  WindowPlacement action_copy_editor_;
  WindowPlacement sync_editor_;
  WindowPlacement action7_zip_editor_;
  WindowPlacement action_delete_editor_;
  WindowPlacement folder_editor_;
  WindowPlacement message_editor_;
  WindowPlacement folder_dynamic_editor_;
  WindowPlacement folder_custom_editor_;
  WindowPlacement main_window_;
  WindowPlacement ftp_select_dlg_;
};

using CESettingsWindowsPointer = CESettingsWindows*;
