// Document modified at : Thursday, April 20, 2017 3:48:18 AM , by user : Pavel , from computer : CREA7OR
// modified at : Sunday, December 01, 2002 05:52:55 PM , by user : Pavel Sokolov , from computer : CREA7OR, build 3408
// modified at : Wednesday, November 27, 2002 04:15:04 AM , by user : Pavel Sokolov , from computer : CREA7OR, build 3207
// modified at : Saturday, November 16, 2002 10:04:26 PM , by user : Pavel Sokolov , from computer : CREA7OR, build 3078
// modified at : Sunday, May 12, 2002 12:28:40 AM , by user : Pavel Sokolov , from computer : CREA7OR
// modified at : Thursday, April 18, 2002 00:33:00 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#ifndef _WIN64
#error BackUpTime requires a 64-bit Windows target.
#endif

#define WINVER 0x0600
#define _WIN32_WINNT 0x0600

#define _AFX_NO_MFC_CONTROLS_IN_DIALOGS
#pragma warning(disable : 4097)  // 7zip
#pragma warning(disable : 4150)  // CDirItem
#pragma warning(disable : 4711)  // automatic inline expansion

#define _CRT_SECURE_NO_WARNINGS

#define VC_EXTRALEAN  // Exclude rarely-used stuff from Windows headers

#define NOMINMAX

// MFC initializes Windows declarations before extension and SDK headers.
// clang-format off
#include <afxwin.h>  // MFC core and standard components
#include <afxcmn.h>    // MFC support for Windows Common Controls
#include <afxdtctl.h>  // MFC support for Internet Explorer 4 Common Controls
#include <afxext.h>    // MFC extensions
#include <afxinet.h>
#include <HtmlHelp.h>
// clang-format on

#include "Definitions.h"

typedef CTime* LPTIME;
typedef CString* LPSTRING;
typedef CWinThread* LPWINTHREAD;
#define BOX AfxMessageBox


#include "CEFile.h"
#include "CEFileError.h"
#include "CEGetFromDll.h"
#include "CEHelper.h"
#include "core_object.h"

#pragma message("Linking Ws2_32.lib")
#pragma comment(lib, "Ws2_32.lib")

#pragma message("Linking Wininet.lib")
#pragma comment(lib, "Wininet.lib")

// Controlls
#include <mmsystem.h>

#include "CButtonST.h"
#include "CEAdvButton.h"
#include "CEDialog.h"
#include "CEListCtrl.h"
#include "CERichEditCtrl.h"
#include "picojson_utils.h"
#include "resource.h"
#include "string_utils.h"

#define MSG_NOTIFYICON (WM_USER + 100)
#define MSG_SHOWWINDOW (WM_USER + 101)
#define MSG_MESSAGE_DELETE_ENRTY (WM_USER + 102)

extern std::unique_ptr<CoreObject> core_instance;

inline LPCORE Core() {
  return core_instance.get();
};

void NewCore();
void DeleteCore();

#define BACKUPTIME _T("BackUpTime v2.0")

#define BACKUPTIME_INFO_PAGE _T("http://www.cezeo.com/products/backuptime/?r3=backuptime20")
#define BACKUPTIME_REG_PAGE _T("http://www.cezeo.com/purchase/backuptime/?r3=backuptime20")
#define BACKUPTIME_CORP_PAGE _T("http://www.cezeo.com/?r3=backuptime20")
#define BACKUPTIME_SUPPORT _T("mailto:support@cezeo.com?subject=About %s")
#define BACKUPTIME_URL_CORP _T("www.cezeo.com")
#define BACKUPTIME_URL_EMAIL _T("support@cezeo.com")

#define BACKUPTIME_URL_BUILD_NUMBER _T("http://www.cezeo.com/files/backuptime.build")
#define BACKUPTIME_URL_INFO_FILE _T("http://www.cezeo.com/files/backuptime.info")
#define BACKUPTIME_URL_SETUP_FILE _T("http://www.cezeo.com/downloads/backuptime.exe?event3=backuptime20")
