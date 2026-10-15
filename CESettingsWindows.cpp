// Document modified at : Friday, March 19, 2010 2:02:48 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CESettingsWindows.cpp: implementation of the CESettingsWindows class.
#include "stdafx.h"

#include "CESettingsWindows.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CESettingsWindows::CESettingsWindows() : CESettings(_T( "Windows Settings" )) {
  memset(&m_stMainWindow, 0, sizeof(WINDOW_SETTINGS));
  memset(&m_stAddEntrys, 0, sizeof(WINDOW_SETTINGS));
  memset(&m_stSchedulerEditor, 0, sizeof(WINDOW_SETTINGS));
  memset(&m_stActionCopyEditor, 0, sizeof(WINDOW_SETTINGS));
  memset(&sync_editor, 0, sizeof(WINDOW_SETTINGS));
  memset(&m_stActionDeleteEditor, 0, sizeof(WINDOW_SETTINGS));
  memset(&m_stFolderEditor, 0, sizeof(WINDOW_SETTINGS));
  memset(&m_stFolderDynamicEditor, 0, sizeof(WINDOW_SETTINGS));
  memset(&m_stFolderCustomEditor, 0, sizeof(WINDOW_SETTINGS));
  memset(&m_stMessageEditor, 0, sizeof(WINDOW_SETTINGS));
  memset(&m_stFtpSelectDlg, 0, sizeof(WINDOW_SETTINGS));
  memset(&m_stAction7ZipEditor, 0, sizeof(WINDOW_SETTINGS));
}

CESettingsWindows::~CESettingsWindows() {
}

BOOL CESettingsWindows::SaveSettings() {
  BOOL result = TRUE;
  result = AfxGetApp()->WriteProfileBinary(m_csSection, L"sync_editor", reinterpret_cast<LPBYTE>(&sync_editor), sizeof(WINDOW_SETTINGS)) &&
           result;
  result = AfxGetApp()->WriteProfileBinary(m_csSection, _T( "m_stMainWindow" ), LPBYTE(&m_stMainWindow), sizeof(WINDOW_SETTINGS)) && result;
  result = AfxGetApp()->WriteProfileBinary(m_csSection, _T( "m_stAddEntrys" ), LPBYTE(&m_stAddEntrys), sizeof(WINDOW_SETTINGS)) && result;
  result =
      AfxGetApp()->WriteProfileBinary(m_csSection, _T( "m_stSchedulerEditor" ), LPBYTE(&m_stSchedulerEditor), sizeof(WINDOW_SETTINGS)) &&
      result;
  result =
      AfxGetApp()->WriteProfileBinary(m_csSection, _T( "m_stActionCopyEditor" ), LPBYTE(&m_stActionCopyEditor), sizeof(WINDOW_SETTINGS)) &&
      result;
  result = AfxGetApp()->WriteProfileBinary(
               m_csSection, _T( "m_stActionDeleteEditor" ), LPBYTE(&m_stActionDeleteEditor), sizeof(WINDOW_SETTINGS)) &&
           result;
  result =
      AfxGetApp()->WriteProfileBinary(m_csSection, _T( "m_stFolderEditor" ), LPBYTE(&m_stFolderEditor), sizeof(WINDOW_SETTINGS)) && result;
  result = AfxGetApp()->WriteProfileBinary(
               m_csSection, _T( "m_stFolderDynamicEditor" ), LPBYTE(&m_stFolderDynamicEditor), sizeof(WINDOW_SETTINGS)) &&
           result;
  result = AfxGetApp()->WriteProfileBinary(
               m_csSection, _T( "m_stFolderCustomEditor" ), LPBYTE(&m_stFolderCustomEditor), sizeof(WINDOW_SETTINGS)) &&
           result;
  result = AfxGetApp()->WriteProfileBinary(m_csSection, _T( "m_stMessageEditor" ), LPBYTE(&m_stMessageEditor), sizeof(WINDOW_SETTINGS)) &&
           result;
  result =
      AfxGetApp()->WriteProfileBinary(m_csSection, _T( "m_stFtpSelectDlg" ), LPBYTE(&m_stFtpSelectDlg), sizeof(WINDOW_SETTINGS)) && result;
  result =
      AfxGetApp()->WriteProfileBinary(m_csSection, _T( "m_stAction7ZipEditor" ), LPBYTE(&m_stAction7ZipEditor), sizeof(WINDOW_SETTINGS)) &&
      result;

  return result;
}

BOOL CESettingsWindows::LoadSettings() {
  CEHelper::GetProfileBinary(m_csSection, L"sync_editor", reinterpret_cast<LPBYTE>(&sync_editor), sizeof(WINDOW_SETTINGS));
  CEHelper::GetProfileBinary(m_csSection, _T( "m_stMainWindow" ), LPBYTE(&m_stMainWindow), sizeof(WINDOW_SETTINGS));
  CEHelper::GetProfileBinary(m_csSection, _T( "m_stAddEntrys" ), LPBYTE(&m_stAddEntrys), sizeof(WINDOW_SETTINGS));
  CEHelper::GetProfileBinary(m_csSection, _T( "m_stSchedulerEditor" ), LPBYTE(&m_stSchedulerEditor), sizeof(WINDOW_SETTINGS));
  CEHelper::GetProfileBinary(m_csSection, _T( "m_stActionCopyEditor" ), LPBYTE(&m_stActionCopyEditor), sizeof(WINDOW_SETTINGS));
  CEHelper::GetProfileBinary(m_csSection, _T( "m_stActionDeleteEditor" ), LPBYTE(&m_stActionDeleteEditor), sizeof(WINDOW_SETTINGS));
  CEHelper::GetProfileBinary(m_csSection, _T( "m_stFolderEditor" ), LPBYTE(&m_stFolderEditor), sizeof(WINDOW_SETTINGS));
  CEHelper::GetProfileBinary(m_csSection, _T( "m_stFolderDynamicEditor" ), LPBYTE(&m_stFolderDynamicEditor), sizeof(WINDOW_SETTINGS));
  CEHelper::GetProfileBinary(m_csSection, _T( "m_stFolderCustomEditor" ), LPBYTE(&m_stFolderCustomEditor), sizeof(WINDOW_SETTINGS));
  CEHelper::GetProfileBinary(m_csSection, _T( "m_stMessageEditor" ), LPBYTE(&m_stMessageEditor), sizeof(WINDOW_SETTINGS));
  CEHelper::GetProfileBinary(m_csSection, _T( "m_stFtpSelectDlg" ), LPBYTE(&m_stFtpSelectDlg), sizeof(WINDOW_SETTINGS));
  CEHelper::GetProfileBinary(m_csSection, _T( "m_stAction7ZipEditor" ), LPBYTE(&m_stAction7ZipEditor), sizeof(WINDOW_SETTINGS));

  return TRUE;
}
