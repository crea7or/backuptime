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

CESettingsSystem::CESettingsSystem() : CESettings(_T( "System Settings" )) {
  m_dwordBuild = AfxGetApp()->GetProfileInt(m_csSection, _T( "m_dwordBuild" ), BUILDCOUNT_NUM);
// should be read at creation
#ifndef _DEBUG
  m_dwordAppBuild = BUILDCOUNT_NUM;
#else
  m_dwordAppBuild = 45660;
#endif
}

CESettingsSystem::~CESettingsSystem() {
#ifndef _DEBUG
  AfxGetApp()->WriteProfileInt(m_csSection, _T( "m_dwordBuild" ), BUILDCOUNT_NUM);
#endif
}

BOOL CESettingsSystem::SaveSettings() {
  BOOL result = TRUE;
  result = AfxGetApp()->WriteProfileInt(m_csSection, _T( "checkFoldersSize" ), checkFoldersSize) && result;
  result = AfxGetApp()->WriteProfileInt(m_csSection, _T( "entriesInLog" ), entriesInLog) && result;
  result = AfxGetApp()->WriteProfileInt(m_csSection, _T( "beepOnErrors" ), beepOnErrors) && result;
  result = AfxGetApp()->WriteProfileInt(m_csSection, _T( "beepOnSpeaker" ), beepOnSpeaker) && result;
  result = AfxGetApp()->WriteProfileString(m_csSection, _T( "m_csUpdateSavePath" ), m_csUpdateSavePath) && result;
  result = AfxGetApp()->WriteProfileInt(m_csSection, _T( "m_dwordCheckedTime" ), m_dwordCheckedTime) && result;
  result = AfxGetApp()->WriteProfileInt(m_csSection, _T( "m_dwordCheckedBuild" ), m_dwordCheckedBuild) && result;
  result = AfxGetApp()->WriteProfileInt(m_csSection, _T( "includeCopiedFilesInLog" ), includeCopiedFilesInLog) && result;

  return result;
}

BOOL CESettingsSystem::LoadSettings() {
  checkFoldersSize = AfxGetApp()->GetProfileInt(m_csSection, _T( "checkFoldersSize" ), FALSE);
  entriesInLog = AfxGetApp()->GetProfileInt(m_csSection, _T( "entriesInLog" ), 2048);
  if (entriesInLog > 1048900) {
    entriesInLog = 1048900;
  }
  beepOnErrors = AfxGetApp()->GetProfileInt(m_csSection, _T( "beepOnErrors" ), TRUE);
  beepOnSpeaker = AfxGetApp()->GetProfileInt(m_csSection, _T( "beepOnSpeaker" ), FALSE);
  m_csUpdateSavePath = AfxGetApp()->GetProfileString(m_csSection, _T( "m_csUpdateSavePath" ), _T( "" ));
  m_dwordCheckedTime = AfxGetApp()->GetProfileInt(m_csSection, _T( "m_dwordCheckedTime" ), 0);
  m_dwordCheckedBuild = AfxGetApp()->GetProfileInt(m_csSection, _T( "m_dwordCheckedBuild" ), 0);
  includeCopiedFilesInLog = AfxGetApp()->GetProfileInt(m_csSection, _T( "includeCopiedFilesInLog" ), FALSE);

  return TRUE;
}
