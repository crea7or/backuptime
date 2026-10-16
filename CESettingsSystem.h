// Document modified at : Sunday, April 25, 2010 8:18:40 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CESettingsSystem.h: interface for the CESettingsSystem class.
#pragma once

#include "CESettings.h"

class CESettingsSystem : public CESettings {
 public:

  CESettingsSystem();
  ~CESettingsSystem() override;

  BOOL SaveSettings() override;
  BOOL LoadSettings() override;

  BOOL check_folders_size_;
  BOOL entries_in_log_;
  BOOL beep_on_errors_;
  BOOL beep_on_speaker_;
  BOOL include_copied_files_in_log_;

  DWORD build_;
  DWORD checked_time_;
  DWORD app_build_;
  DWORD checked_build_;

  CString update_save_path_;
};
