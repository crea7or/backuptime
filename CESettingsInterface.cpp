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
  result = AfxGetApp()->WriteProfileString(m_csSection, _T( "m_csLanguage" ), m_csLanguage) && result;
  result = AfxGetApp()->WriteProfileInt(m_csSection, _T( "listCtrlGrid" ), listCtrlGrid) && result;
  result = AfxGetApp()->WriteProfileInt(m_csSection, _T( "askBeforeExit" ), askBeforeExit) && result;
  result = AfxGetApp()->WriteProfileInt(m_csSection, _T( "runMinimized" ), runMinimized) && result;
  result = AfxGetApp()->WriteProfileInt(m_csSection, _T( "startAtBoot" ), startAtBoot) && result;
  result = AfxGetApp()->WriteProfileInt(m_csSection, _T( "systemTrayIcon" ), systemTrayIcon) && result;
  result = AfxGetApp()->WriteProfileInt(m_csSection, _T( "checkForUpdates" ), checkForUpdates) && result;

  return SetStartupRegistration(startAtBoot) && result;
}

BOOL CESettingsInterface::SetStartupRegistration(BOOL enabled) {
  if (enabled) {
    return CEHelper::WriteStringToRegistry(StartupRegistryRoot(),
                                           _T( "Software\\Microsoft\\Windows\\CurrentVersion\\Run" ),
                                           _T( "BackUpTime" ),
                                           _T( "\"" ) + Core()->GetRunTimeSet()->m_csAppPath + _T( "BackUp.exe\"" ));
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
  m_csLanguage = AfxGetApp()->GetProfileString(m_csSection, _T( "m_csLanguage" ), _T( "English" ));
#endif

  listCtrlGrid = AfxGetApp()->GetProfileInt(m_csSection, _T( "listCtrlGrid" ), TRUE);
  runMinimized = AfxGetApp()->GetProfileInt(m_csSection, _T( "runMinimized" ), TRUE);
  startAtBoot = AfxGetApp()->GetProfileInt(m_csSection, _T( "startAtBoot" ), TRUE);
  systemTrayIcon = AfxGetApp()->GetProfileInt(m_csSection, _T( "systemTrayIcon" ), TRUE);
  askBeforeExit = AfxGetApp()->GetProfileInt(m_csSection, _T( "askBeforeExit" ), FALSE);
  checkForUpdates = AfxGetApp()->GetProfileInt(m_csSection, _T( "checkForUpdates" ), TRUE);

  return TRUE;
}
