// Document modified at : Thursday, April 20, 2017 3:45:42 AM , by user : Pavel , from computer : CREA7OR
// CESettingsRunTime.cpp: implementation of the CESettingsRunTime class.
#include "stdafx.h"

#include "CESettingsRunTime.h"

#include "Lmcons.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CESettingsRunTime::CESettingsRunTime() : CESettings(_T( "RunTime Settings" )) {
  system_tray_wnd_ = nullptr;
  shutdown_privilege_available_ = TRUE;
  shutdown_in_progress_ = FALSE;
  // m_boolWindows8andLater = FALSE;
}

CESettingsRunTime::~CESettingsRunTime() {
}

BOOL CESettingsRunTime::SaveSettings() {
  return TRUE;
}

BOOL CESettingsRunTime::LoadSettings() {
  BOOL result = FALSE;

  DWORD size = GetCurrentDirectory(0, 0);
  GetCurrentDirectory(size, application_path_.GetBufferSetLength(size));
  application_path_.ReleaseBuffer();
  CEHelper::CompleteSlash(&application_path_);
  executable_path_ = application_path_ + _T( "BackUp.exe" );

  /*
  DWORD dwVersion = GetVersion();
  // Get the Windows version.
  DWORD dwMajorVersion = ( DWORD )( LOBYTE( LOWORD( dwVersion )));
  DWORD dwMinorVersion = ( DWORD )( HIBYTE( LOWORD( dwVersion )));

  if ( dwMajorVersion >= 6 && dwMinorVersion >= 2 )
  {
   // m_boolWindows8andLater = TRUE;
  }
  */

  // End NT check
  // Get local computer name
  DWORD machine_size = MAX_COMPUTERNAME_LENGTH + 1;
  GetComputerName(computer_name_.GetBufferSetLength(MAX_COMPUTERNAME_LENGTH + 1), &machine_size);
  computer_name_.ReleaseBuffer(-1);
  // Get User name of local computer
  DWORD user_size = (UNLEN + 1);
  BOOL success = GetUserName(user_name_.GetBufferSetLength(UNLEN + 1), &user_size);
  user_name_.ReleaseBuffer(-1);
  if (!success) {
    user_name_ = _T( "Default" );
  }
  // End get user name
  // Complete paths

  if (CreateFoldersRetail()) {
    result = TRUE;
  } else {
    if (CreateFoldersDebug()) {
      result = TRUE;
    }
  }

  AfxGetApp()->WriteProfileString(section_, _T( "m_csUserDataFolder" ), user_data_folder_);
  AfxGetApp()->WriteProfileString(section_, _T( "m_csExePath" ), executable_path_);

  CEHelper::CompleteSlash(&user_data_folder_);

  system_tray_wnd_ = ::FindWindow(_T( "Shell_TrayWnd" ), _T( "" ));

  shutdown_privilege_available_ = client_only_ ? FALSE : EnableShutdownPrivilege();
  return result;
}

BOOL CESettingsRunTime::EnableShutdownPrivilege() {
  BOOL enabled = FALSE;
  HANDLE h_token;
  TOKEN_PRIVILEGES tkp;
  // Get a token for this process.
  if (OpenProcessToken(GetCurrentProcess(), TOKEN_ADJUST_PRIVILEGES | TOKEN_QUERY, &h_token)) {
    if (LookupPrivilegeValue(NULL, SE_SHUTDOWN_NAME, &tkp.Privileges[0].Luid)) {
      tkp.PrivilegeCount = 1;  // one privilege to set
      tkp.Privileges[0].Attributes = SE_PRIVILEGE_ENABLED;

      // Get the shutdown privilege for this process.
      AdjustTokenPrivileges(h_token, FALSE, &tkp, 0, (PTOKEN_PRIVILEGES)NULL, 0);
      // Cannot test the return value of AdjustTokenPrivileges.
      if (GetLastError() == ERROR_SUCCESS) {
        enabled = TRUE;
      }
    }
    CloseHandle(h_token);
  }
  return enabled;
}

BOOL CESettingsRunTime::CreateFoldersDebug() {
  BOOL result = FALSE;
  CString app_data;
  if (!app_data.IsEmpty()) {
    CEHelper::CompleteSlash(&app_data);
    app_data += _T( "Users\\" );
    if (CEFile::CreateFolder(app_data) == FALSE) {
      AfxMessageBox(_T( "Cannot create the APPDATA folder" ));
      return FALSE;
    } else {
      CEHelper::CompleteSlash(&app_data);
      app_data += user_name_;
      if (CEFile::CreateFolder(app_data) == FALSE) {
        AfxMessageBox(_T( "Cannot create the APPDATA folder" ));
        return FALSE;
      } else {
        user_data_folder_ = app_data;
        result = TRUE;
      }
    }
  }
  return result;
}

BOOL CESettingsRunTime::CreateFoldersRetail() {
  BOOL result = FALSE;

  CString app_data, folder;

  HRESULT result_code = ReadKnownFolder(CSIDL_APPDATA | CSIDL_FLAG_CREATE, &app_data);
  if (result_code != S_OK) {
    app_data.Empty();
  }

  result_code = ReadKnownFolder(CSIDL_PERSONAL | CSIDL_FLAG_CREATE, &my_documents_path_);
  if (result_code != S_OK) {
    my_documents_path_.Empty();
  }

  if (!app_data.IsEmpty()) {
    CEHelper::CompleteSlash(&app_data);
    app_data += _T( "CEZEO software" );
    if (CEFile::CreateFolder(app_data) == FALSE) {
      AfxMessageBox(_T( "Cannot create the APPDATA folder" ));
      return FALSE;
    } else {
      CEHelper::CompleteSlash(&app_data);
      app_data += _T( "BackUpTime" );
      if (CEFile::CreateFolder(app_data) == FALSE) {
        AfxMessageBox(_T( "Cannot create the APPDATA folder" ));
        return FALSE;
      } else {
        user_data_folder_ = app_data;
        result = TRUE;
      }
    }
  }
  return result;
}

HRESULT CESettingsRunTime::ReadKnownFolder(int folder, CString* path) {
  const HRESULT result = SHGetFolderPath(nullptr, folder, nullptr, SHGFP_TYPE_CURRENT, path->GetBufferSetLength(_MAX_PATH));
  path->ReleaseBuffer();
  return result;
}
