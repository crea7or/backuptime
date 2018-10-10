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

  AfxGetApp()->WriteProfileInt( m_csSection, _T( "m_boolListCtrlGrid" ), m_boolListCtrlGrid );
  AfxGetApp()->WriteProfileInt( m_csSection, _T( "m_boolAskForExit" ), m_boolAskForExit );

  AfxGetApp()->WriteProfileInt( m_csSection, _T( "m_boolRunMinimised" ), m_boolRunMinimised );
  AfxGetApp()->WriteProfileInt( m_csSection, _T( "m_boolStartUp" ), m_boolStartUp );
  AfxGetApp()->WriteProfileInt( m_csSection, _T( "m_boolSystemTray" ), m_boolSystemTray );
  AfxGetApp()->WriteProfileInt( m_csSection, _T( "m_boolSimpleScheduleCreation" ), m_boolSimpleScheduleCreation );


  AfxGetApp()->WriteProfileInt( m_csSection, _T( "m_boolCheckForUpdates" ), m_boolCheckForUpdates );


  if ( m_boolStartUp )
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

  m_boolListCtrlGrid = AfxGetApp()->GetProfileInt( m_csSection, _T( "m_boolListCtrlGrid" ), TRUE );

  m_boolRunMinimised = AfxGetApp()->GetProfileInt( m_csSection, _T( "m_boolRunMinimised" ), FALSE );
  m_boolStartUp = AfxGetApp()->GetProfileInt( m_csSection, _T( "m_boolStartUp" ), TRUE );
  m_boolSystemTray = AfxGetApp()->GetProfileInt( m_csSection, _T( "m_boolSystemTray" ), TRUE );
  m_boolAskForExit = AfxGetApp()->GetProfileInt( m_csSection, _T( "m_boolAskForExit" ), FALSE );

  m_boolSimpleScheduleCreation = AfxGetApp()->GetProfileInt( m_csSection, _T( "m_boolSimpleScheduleCreation" ), TRUE );

  m_boolCheckForUpdates = AfxGetApp()->GetProfileInt( m_csSection, _T( "m_boolCheckForUpdates" ), TRUE );

  return TRUE;
}
