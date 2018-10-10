// Document modified at : Sunday, April 25, 2010 8:28:46 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CESettingsSystem.cpp: implementation of the CESettingsSystem class.
#include "stdafx.h"
#include "CESettingsSystem.h"
#include "AutoBuildCount.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CESettingsSystem::CESettingsSystem() : CESettings( _T( "System Settings" ))
{
  m_dwordBuild = AfxGetApp()->GetProfileInt( m_csSection, _T( "m_dwordBuild" ), BUILDCOUNT_NUM );
  // should be read at creation
  #ifndef _DEBUG
  m_dwordAppBuild = BUILDCOUNT_NUM;
  #else
  m_dwordAppBuild = 45660;
  #endif
}

CESettingsSystem::~CESettingsSystem()
{
  #ifndef _DEBUG
  AfxGetApp()->WriteProfileInt( m_csSection, _T( "m_dwordBuild" ), BUILDCOUNT_NUM );
  #endif
}

BOOL CESettingsSystem::SaveSettings()
{
  //	AfxGetApp()->WriteProfileString( m_csSection , "m_csLanguage", m_csLanguage );
  //	AfxGetApp()->WriteProfileInt( m_csSection , "m_intXpos", m_intXpos );

  AfxGetApp()->WriteProfileInt( m_csSection, _T( "m_boolCheckFoldersSize" ), m_boolCheckFoldersSize );
  AfxGetApp()->WriteProfileInt( m_csSection, _T( "m_intEntriesInTheLog" ), m_intEntriesInTheLog );
  AfxGetApp()->WriteProfileInt( m_csSection, _T( "m_boolBeepOnError" ), m_boolBeepOnError );
  AfxGetApp()->WriteProfileInt( m_csSection, _T( "m_boolBeepOnSpeaker" ), m_boolBeepOnSpeaker );
  //	AfxGetApp()->WriteProfileInt( m_csSection , _T("m_boolSystemCopy"), m_boolSystemCopy );

  AfxGetApp()->WriteProfileString( m_csSection, _T( "m_csUpdateSavePath" ), m_csUpdateSavePath );
  AfxGetApp()->WriteProfileInt( m_csSection, _T( "m_dwordCheckedTime" ), m_dwordCheckedTime );
  AfxGetApp()->WriteProfileInt( m_csSection, _T( "m_dwordCheckedBuild" ), m_dwordCheckedBuild );
  AfxGetApp()->WriteProfileInt( m_csSection, _T( "m_boolIncludeCopiedFilesInLog" ), m_boolIncludeCopiedFilesInLog );

  //	AfxGetApp()->WriteProfileInt( m_csSection , _T("m_dwordMemoryToCopy"), m_dwordMemoryToCopy );


  return TRUE;
}

BOOL CESettingsSystem::LoadSettings()
{
  //	m_csLanguage = AfxGetApp()->GetProfileString( m_csSection, "m_csLanguage", "English" );
  //	m_intXpos = AfxGetApp()->GetProfileInt( m_csSection , "m_intXpos", 0 );

  m_boolCheckFoldersSize = AfxGetApp()->GetProfileInt( m_csSection, _T( "m_boolCheckFoldersSize" ), TRUE );
  m_intEntriesInTheLog = AfxGetApp()->GetProfileInt( m_csSection, _T( "m_intEntriesInTheLog" ), 2048 );
  if ( m_intEntriesInTheLog > 1048900 )
  {
    m_intEntriesInTheLog = 1048900;
  }
  m_boolBeepOnError = AfxGetApp()->GetProfileInt( m_csSection, _T( "m_boolBeepOnError" ), TRUE );
  m_boolBeepOnSpeaker = AfxGetApp()->GetProfileInt( m_csSection, _T( "m_boolBeepOnSpeaker" ), FALSE );
  //	m_boolSystemCopy = AfxGetApp()->GetProfileInt( m_csSection , _T("m_boolSystemCopy"), TRUE );

  m_csUpdateSavePath = AfxGetApp()->GetProfileString( m_csSection, _T( "m_csUpdateSavePath" ), _T( "" ));
  m_dwordCheckedTime = AfxGetApp()->GetProfileInt( m_csSection, _T( "m_dwordCheckedTime" ), 0 );
  m_dwordCheckedBuild = AfxGetApp()->GetProfileInt( m_csSection, _T( "m_dwordCheckedBuild" ), 0 );

  //	m_dwordMemoryToCopy = AfxGetApp()->GetProfileInt( m_csSection , _T("m_dwordMemoryToCopy"), 10 );

  m_boolIncludeCopiedFilesInLog = AfxGetApp()->GetProfileInt( m_csSection, _T( "m_boolIncludeCopiedFilesInLog" ), TRUE );

  return TRUE;
}
