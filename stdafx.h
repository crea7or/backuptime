// Document modified at : Thursday, April 20, 2017 3:48:18 AM , by user : Pavel , from computer : CREA7OR
// modified at : Sunday, December 01, 2002 05:52:55 PM , by user : Pavel Sokolov , from computer : CREA7OR, build 3408
// modified at : Wednesday, November 27, 2002 04:15:04 AM , by user : Pavel Sokolov , from computer : CREA7OR, build 3207
// modified at : Saturday, November 16, 2002 10:04:26 PM , by user : Pavel Sokolov , from computer : CREA7OR, build 3078
// modified at : Sunday, May 12, 2002 12:28:40 AM , by user : Pavel Sokolov , from computer : CREA7OR
// modified at : Thursday, April 18, 2002 00:33:00 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#ifdef NDEBUG // /Og (global optimizations), /Os (favor small code), /Oy (no frame pointers)
#pragma optimize("g",on)  // /Oy does not exist on x64
#endif

#define WINVER 0x0600  // Vista: the oldest x64 Windows with the file APIs sync uses
#define _WIN32_WINNT 0x0600

#define _AFX_NO_MFC_CONTROLS_IN_DIALOGS
#pragma warning( disable : 4097 )  // 7zip
#pragma warning( disable : 4150 )  // CDirItem
#pragma warning( disable : 4711 )  // automatic inline expansion

#define _CRT_SECURE_NO_WARNINGS

#define VC_EXTRALEAN		// Exclude rarely-used stuff from Windows headers

#define NOMINMAX

#include <afxwin.h>         // MFC core and standard components
#include <afxext.h>         // MFC extensions
#include <afxcmn.h>			// MFC support for Windows Common Controls
#include <afxdtctl.h>		// MFC support for Internet Explorer 4 Common Controls
#include <afxinet.h>
#include <HtmlHelp.h>

#include "definitions.h"

typedef CTime* LPTIME;
typedef CString* LPSTRING;
typedef CWinThread* LPWINTHREAD;
#define BOX AfxMessageBox

#include "pointer_auto_array.h"
#include "critical_section.h"
#include "get_from_dll.h"
#include "helper.h"
#include "file_error.h"
#include "file.h"
#include "object_array.h"
#include "core_object.h"

#pragma message( "Linking Ws2_32.lib" )
#pragma comment( lib, "Ws2_32.lib" )

#pragma message( "Linking Wininet.lib" )
#pragma comment( lib, "Wininet.lib" )

// Controlls
#include "resource.h"
#include "button_st.h"
#include "advanced_button.h"
#include "list_control.h"
#include "dialog.h"

#include "rich_edit_control.h"
#include "multimedia_timer.h"

#include "string_utils.h"
#include "picojson_utils.h"

#define MSG_NOTIFYICON ( WM_USER + 100 )
#define MSG_SHOWWINDOW ( WM_USER + 101 )
#define MSG_MESSAGE_DELETE_ENRTY ( WM_USER + 102 )

extern LPCORE mp_ceCore;
inline LPCORE Core()
{
  return mp_ceCore;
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
