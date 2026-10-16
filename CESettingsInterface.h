// Document modified at : Tuesday, February 06, 2007 08:39:01 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CESettingsInterface.h: interface for the CESettingsInterface class.
#pragma once

#include "CESettings.h"

class CESettingsInterface : public CESettings {
 public:

  CESettingsInterface();
  ~CESettingsInterface() override;

  BOOL SaveSettings() override;
  BOOL LoadSettings() override;

  CString language_;
  BOOL list_grid_;
  BOOL run_minimized_;
  BOOL ask_before_exit_;
  BOOL start_at_boot_;
  BOOL system_tray_icon_;
  BOOL check_for_updates_;
  LOGFONT font_style_text_;

 protected:

  virtual BOOL SetStartupRegistration(BOOL enabled);
  HKEY StartupRegistryRoot() const;
};
