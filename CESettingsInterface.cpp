// Document modified at : Saturday, March 20, 2010 3:45:46 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CESettingsInterface.cpp: implementation of the CESettingsInterface class.
#include "stdafx.h"

#include "CESettingsInterface.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CESettingsInterface::CESettingsInterface() : CESettings(_T( "Interface Settings" )) {
}

CESettingsInterface::~CESettingsInterface() {
}

BOOL CESettingsInterface::SaveSettings() {
  BOOL result = TRUE;
  result = AfxGetApp()->WriteProfileString(section_, _T( "m_csLanguage" ), language_) && result;
  result = AfxGetApp()->WriteProfileInt(section_, _T( "listCtrlGrid" ), list_grid_) && result;
  result = AfxGetApp()->WriteProfileInt(section_, _T( "askBeforeExit" ), ask_before_exit_) && result;
  result = AfxGetApp()->WriteProfileInt(section_, _T( "runMinimized" ), run_minimized_) && result;
  result = AfxGetApp()->WriteProfileInt(section_, _T( "startAtBoot" ), start_at_boot_) && result;
  result = AfxGetApp()->WriteProfileInt(section_, _T( "systemTrayIcon" ), system_tray_icon_) && result;
  result = AfxGetApp()->WriteProfileInt(section_, _T( "checkForUpdates" ), check_for_updates_) && result;

  return SetStartupRegistration(start_at_boot_) && result;
}

BOOL CESettingsInterface::SetStartupRegistration(BOOL enabled) {
  if (enabled) {
    return CEHelper::WriteStringToRegistry(StartupRegistryRoot(),
                                           _T( "Software\\Microsoft\\Windows\\CurrentVersion\\Run" ),
                                           _T( "BackUpTime" ),
                                           _T( "\"" ) + Core()->GetRunTimeSet()->application_path_ + _T( "BackUp.exe\"" ));
  } else {
    return CEHelper::DeleteStringFromRegistry(
        StartupRegistryRoot(), _T( "Software\\Microsoft\\Windows\\CurrentVersion\\Run" ), _T( "BackUpTime" ));
  }
}

HKEY CESettingsInterface::StartupRegistryRoot() const {
  return Core() && Core()->ClientOnly() ? HKEY_CURRENT_USER : HKEY_LOCAL_MACHINE;
}

BOOL CESettingsInterface::LoadSettings() {
#ifdef VERSION_RUS
  m_csLanguage = AfxGetApp()->GetProfileString(m_csSection, _T( "m_csLanguage" ), _T( "Russian" ));
#else
  language_ = AfxGetApp()->GetProfileString(section_, _T( "m_csLanguage" ), _T( "English" ));
#endif

  list_grid_ = AfxGetApp()->GetProfileInt(section_, _T( "listCtrlGrid" ), TRUE);
  run_minimized_ = AfxGetApp()->GetProfileInt(section_, _T( "runMinimized" ), TRUE);
  start_at_boot_ = AfxGetApp()->GetProfileInt(section_, _T( "startAtBoot" ), TRUE);
  system_tray_icon_ = AfxGetApp()->GetProfileInt(section_, _T( "systemTrayIcon" ), TRUE);
  ask_before_exit_ = AfxGetApp()->GetProfileInt(section_, _T( "askBeforeExit" ), FALSE);
  check_for_updates_ = AfxGetApp()->GetProfileInt(section_, _T( "checkForUpdates" ), TRUE);

  return TRUE;
}
