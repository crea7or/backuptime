// Document modified at : Saturday, March 20, 2010 3:45:46 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CESettingsInterface.cpp: implementation of the CESettingsInterface class.
#include "stdafx.h"
#include "CESettingsInterface.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CESettingsInterface::CESettingsInterface() : CESettings( _T( "Interface Settings" ))
{}

CESettingsInterface::~CESettingsInterface()
{}

BOOL CESettingsInterface::SaveSettings()
{
  AfxGetApp()->WriteProfileString( m_csSection, _T( "m_csLanguage" ), m_csLanguage );
  AfxGetApp()->WriteProfileInt( m_csSection, _T( "listCtrlGrid" ), listCtrlGrid );
  AfxGetApp()->WriteProfileInt( m_csSection, _T( "askBeforeExit" ), askBeforeExit );
  AfxGetApp()->WriteProfileInt( m_csSection, _T( "runMinimized" ), runMinimized );
  AfxGetApp()->WriteProfileInt( m_csSection, _T( "startAtBoot" ), startAtBoot );
  AfxGetApp()->WriteProfileInt( m_csSection, _T( "systemTrayIcon" ), systemTrayIcon );
  AfxGetApp()->WriteProfileInt( m_csSection, _T( "m_boolSimpleScheduleCreation" ), m_boolSimpleScheduleCreation );
  AfxGetApp()->WriteProfileInt( m_csSection, _T( "checkForUpdates" ), checkForUpdates );

  if ( startAtBoot )
  {
    CEHelper::WriteStringToRegistry( HKEY_LOCAL_MACHINE, _T( "Software\\Microsoft\\Windows\\CurrentVersion\\Run" ), _T( "BackUpTime" ), _T( "\"" ) + Core()->GetRunTimeSet()->m_csAppPath + _T( "BackUp.exe\"" ));
  }
  else
  {
    CEHelper::DeleteStringFromRegistry( HKEY_LOCAL_MACHINE, _T( "Software\\Microsoft\\Windows\\CurrentVersion\\Run" ), _T( "BackUpTime" ));
  }

  return TRUE;
}

BOOL CESettingsInterface::LoadSettings()
{
  #ifdef VERSION_RUS
  m_csLanguage = AfxGetApp()->GetProfileString( m_csSection, _T( "m_csLanguage" ), _T( "Russian" ));
  #endif
  #ifdef VERSION_ENG
  m_csLanguage = AfxGetApp()->GetProfileString( m_csSection, _T( "m_csLanguage" ), _T( "English" ));
  #endif

  listCtrlGrid = AfxGetApp()->GetProfileInt( m_csSection, _T( "listCtrlGrid" ), TRUE );
  runMinimized = AfxGetApp()->GetProfileInt( m_csSection, _T( "runMinimized" ), FALSE );
  startAtBoot = AfxGetApp()->GetProfileInt( m_csSection, _T( "startAtBoot" ), TRUE );
  systemTrayIcon = AfxGetApp()->GetProfileInt( m_csSection, _T( "systemTrayIcon" ), TRUE );
  askBeforeExit = AfxGetApp()->GetProfileInt( m_csSection, _T( "askBeforeExit" ), FALSE );
  m_boolSimpleScheduleCreation = AfxGetApp()->GetProfileInt( m_csSection, _T( "m_boolSimpleScheduleCreation" ), TRUE );
  checkForUpdates = AfxGetApp()->GetProfileInt( m_csSection, _T( "checkForUpdates" ), TRUE );

  return TRUE;
}
