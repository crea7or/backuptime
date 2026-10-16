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
  memset(&main_window_, 0, sizeof(WindowPlacement));
  memset(&add_entries_, 0, sizeof(WindowPlacement));
  memset(&scheduler_editor_, 0, sizeof(WindowPlacement));
  memset(&action_copy_editor_, 0, sizeof(WindowPlacement));
  memset(&sync_editor_, 0, sizeof(WindowPlacement));
  memset(&action_delete_editor_, 0, sizeof(WindowPlacement));
  memset(&folder_editor_, 0, sizeof(WindowPlacement));
  memset(&folder_dynamic_editor_, 0, sizeof(WindowPlacement));
  memset(&folder_custom_editor_, 0, sizeof(WindowPlacement));
  memset(&message_editor_, 0, sizeof(WindowPlacement));
  memset(&ftp_select_dlg_, 0, sizeof(WindowPlacement));
  memset(&action7_zip_editor_, 0, sizeof(WindowPlacement));
}

CESettingsWindows::~CESettingsWindows() {
}

BOOL CESettingsWindows::SaveSettings() {
  BOOL result = TRUE;
  result =
      AfxGetApp()->WriteProfileBinary(section_, L"sync_editor", reinterpret_cast<LPBYTE>(&sync_editor_), sizeof(WindowPlacement)) && result;
  result = AfxGetApp()->WriteProfileBinary(section_, _T( "m_stMainWindow" ), LPBYTE(&main_window_), sizeof(WindowPlacement)) && result;
  result = AfxGetApp()->WriteProfileBinary(section_, _T( "m_stAddEntrys" ), LPBYTE(&add_entries_), sizeof(WindowPlacement)) && result;
  result =
      AfxGetApp()->WriteProfileBinary(section_, _T( "m_stSchedulerEditor" ), LPBYTE(&scheduler_editor_), sizeof(WindowPlacement)) && result;
  result = AfxGetApp()->WriteProfileBinary(section_, _T( "m_stActionCopyEditor" ), LPBYTE(&action_copy_editor_), sizeof(WindowPlacement)) &&
           result;
  result =
      AfxGetApp()->WriteProfileBinary(section_, _T( "m_stActionDeleteEditor" ), LPBYTE(&action_delete_editor_), sizeof(WindowPlacement)) &&
      result;
  result = AfxGetApp()->WriteProfileBinary(section_, _T( "m_stFolderEditor" ), LPBYTE(&folder_editor_), sizeof(WindowPlacement)) && result;
  result = AfxGetApp()->WriteProfileBinary(
               section_, _T( "m_stFolderDynamicEditor" ), LPBYTE(&folder_dynamic_editor_), sizeof(WindowPlacement)) &&
           result;
  result =
      AfxGetApp()->WriteProfileBinary(section_, _T( "m_stFolderCustomEditor" ), LPBYTE(&folder_custom_editor_), sizeof(WindowPlacement)) &&
      result;
  result =
      AfxGetApp()->WriteProfileBinary(section_, _T( "m_stMessageEditor" ), LPBYTE(&message_editor_), sizeof(WindowPlacement)) && result;
  result = AfxGetApp()->WriteProfileBinary(section_, _T( "m_stFtpSelectDlg" ), LPBYTE(&ftp_select_dlg_), sizeof(WindowPlacement)) && result;
  result = AfxGetApp()->WriteProfileBinary(section_, _T( "m_stAction7ZipEditor" ), LPBYTE(&action7_zip_editor_), sizeof(WindowPlacement)) &&
           result;

  return result;
}

BOOL CESettingsWindows::LoadSettings() {
  CEHelper::GetProfileBinary(section_, L"sync_editor", reinterpret_cast<LPBYTE>(&sync_editor_), sizeof(WindowPlacement));
  CEHelper::GetProfileBinary(section_, _T( "m_stMainWindow" ), LPBYTE(&main_window_), sizeof(WindowPlacement));
  CEHelper::GetProfileBinary(section_, _T( "m_stAddEntrys" ), LPBYTE(&add_entries_), sizeof(WindowPlacement));
  CEHelper::GetProfileBinary(section_, _T( "m_stSchedulerEditor" ), LPBYTE(&scheduler_editor_), sizeof(WindowPlacement));
  CEHelper::GetProfileBinary(section_, _T( "m_stActionCopyEditor" ), LPBYTE(&action_copy_editor_), sizeof(WindowPlacement));
  CEHelper::GetProfileBinary(section_, _T( "m_stActionDeleteEditor" ), LPBYTE(&action_delete_editor_), sizeof(WindowPlacement));
  CEHelper::GetProfileBinary(section_, _T( "m_stFolderEditor" ), LPBYTE(&folder_editor_), sizeof(WindowPlacement));
  CEHelper::GetProfileBinary(section_, _T( "m_stFolderDynamicEditor" ), LPBYTE(&folder_dynamic_editor_), sizeof(WindowPlacement));
  CEHelper::GetProfileBinary(section_, _T( "m_stFolderCustomEditor" ), LPBYTE(&folder_custom_editor_), sizeof(WindowPlacement));
  CEHelper::GetProfileBinary(section_, _T( "m_stMessageEditor" ), LPBYTE(&message_editor_), sizeof(WindowPlacement));
  CEHelper::GetProfileBinary(section_, _T( "m_stFtpSelectDlg" ), LPBYTE(&ftp_select_dlg_), sizeof(WindowPlacement));
  CEHelper::GetProfileBinary(section_, _T( "m_stAction7ZipEditor" ), LPBYTE(&action7_zip_editor_), sizeof(WindowPlacement));

  return TRUE;
}
