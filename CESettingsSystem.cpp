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
  build_ = AfxGetApp()->GetProfileInt(section_, _T( "m_dwordBuild" ), BUILDCOUNT_NUM);
// should be read at creation
#ifndef _DEBUG
  app_build_ = BUILDCOUNT_NUM;
#else
  app_build_ = 45660;
#endif
}

CESettingsSystem::~CESettingsSystem() {
#ifndef _DEBUG
  AfxGetApp()->WriteProfileInt(section_, _T( "m_dwordBuild" ), BUILDCOUNT_NUM);
#endif
}

BOOL CESettingsSystem::SaveSettings() {
  BOOL result = TRUE;
  result = AfxGetApp()->WriteProfileInt(section_, _T( "checkFoldersSize" ), check_folders_size_) && result;
  result = AfxGetApp()->WriteProfileInt(section_, _T( "entriesInLog" ), entries_in_log_) && result;
  result = AfxGetApp()->WriteProfileInt(section_, _T( "beepOnErrors" ), beep_on_errors_) && result;
  result = AfxGetApp()->WriteProfileInt(section_, _T( "beepOnSpeaker" ), beep_on_speaker_) && result;
  result = AfxGetApp()->WriteProfileString(section_, _T( "m_csUpdateSavePath" ), update_save_path_) && result;
  result = AfxGetApp()->WriteProfileInt(section_, _T( "m_dwordCheckedTime" ), checked_time_) && result;
  result = AfxGetApp()->WriteProfileInt(section_, _T( "m_dwordCheckedBuild" ), checked_build_) && result;
  result = AfxGetApp()->WriteProfileInt(section_, _T( "includeCopiedFilesInLog" ), include_copied_files_in_log_) && result;

  return result;
}

BOOL CESettingsSystem::LoadSettings() {
  check_folders_size_ = AfxGetApp()->GetProfileInt(section_, _T( "checkFoldersSize" ), FALSE);
  entries_in_log_ = AfxGetApp()->GetProfileInt(section_, _T( "entriesInLog" ), 2048);
  if (entries_in_log_ > 1048900) {
    entries_in_log_ = 1048900;
  }
  beep_on_errors_ = AfxGetApp()->GetProfileInt(section_, _T( "beepOnErrors" ), TRUE);
  beep_on_speaker_ = AfxGetApp()->GetProfileInt(section_, _T( "beepOnSpeaker" ), FALSE);
  update_save_path_ = AfxGetApp()->GetProfileString(section_, _T( "m_csUpdateSavePath" ), _T( "" ));
  checked_time_ = AfxGetApp()->GetProfileInt(section_, _T( "m_dwordCheckedTime" ), 0);
  checked_build_ = AfxGetApp()->GetProfileInt(section_, _T( "m_dwordCheckedBuild" ), 0);
  include_copied_files_in_log_ = AfxGetApp()->GetProfileInt(section_, _T( "includeCopiedFilesInLog" ), FALSE);

  return TRUE;
}
