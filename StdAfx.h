// Document modified at : Friday, July 11, 2014 8:24:47 PM , by user : Pavel Sokolov , from computer : XPDEVELOPMENT
// modified at : Sunday, December 01, 2002 05:52:55 PM , by user : Pavel Sokolov , from computer : CREA7OR, build 3408
// modified at : Wednesday, November 27, 2002 04:15:04 AM , by user : Pavel Sokolov , from computer : CREA7OR, build 3207
// modified at : Saturday, November 16, 2002 10:04:26 PM , by user : Pavel Sokolov , from computer : CREA7OR, build 3078
// modified at : Sunday, May 12, 2002 12:28:40 AM , by user : Pavel Sokolov , from computer : CREA7OR
// modified at : Thursday, April 18, 2002 00:33:00 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#ifdef NDEBUG // /Og (global optimizations), /Os (favor small code), /Oy (no frame pointers)
#pragma optimize("gy",on)
#pragma comment(linker,"/FILEALIGN:0x200")
#endif

#define WINVER 0x0501
#define _WIN32_WINNT 0x0501

#define _AFX_NO_MFC_CONTROLS_IN_DIALOGS 
#pragma warning( disable : 4097 ) //7zip
#pragma warning( disable : 4150 )  // CDirItem
#pragma warning( disable : 4711 )  // automatic inline expansion

#define _CRT_SECURE_NO_WARNINGS

#define VERSION_ENG
//#define VERSION_RUS

#define VC_EXTRALEAN		// Exclude rarely-used stuff from Windows headers

#include <afxwin.h>         // MFC core and standard components
#include <afxext.h>         // MFC extensions
#include <afxdtctl.h>		// MFC support for Internet Explorer 4 Common Controls
#include <afxcmn.h>			// MFC support for Windows Common Controls
#include <afxpriv.h>
#include <afxinet.h>
#include <HtmlHelp.h>
#include "asprotect.h"

#include "Definitions.h"

typedef CTime* LPTIME;
typedef CString* LPSTRING;
typedef CWinThread* LPWINTHREAD;
#define BOX AfxMessageBox

#include "CEPtrAutoArray.h"
#include "CECriticalSection.h"
#include "CEGetFromDll.h"
#include "CEHelper.h"
#include "CEFileError.h"
#include "CEFile.h"
#include "CEOArray.h"
#include "CECore.h"





#pragma message( "Linking Ws2_32.lib" )
#pragma comment( lib, "Ws2_32.lib" )

#pragma message( "Linking Wininet.lib" )
#pragma comment( lib, "Wininet.lib" )


// Controlls
#include "resource.h"
#include "CButtonST.h"
#include "CEAdvButton.h"
#include "CEListCtrl.h"
#include "CEDialog.h"

#include "CERichEditCtrl.h"
#include "CEMMtimer.h"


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

#define BACKUPTIME _T("BackUpTime v1.7")

#ifdef VERSION_RUS
	#define BACKUPTIME_INFO_PAGE _T("http://www.cezeo.ru/products/backuptime/?r3=backuptime17")
	#define BACKUPTIME_REG_PAGE _T("http://www.cezeo.ru/purchase/backuptime/?r3=backuptime17")
	#define BACKUPTIME_ABT_INFO_PAGE _T("http://www.cezeo.ru/products/backuptime/?r3=backuptime17abt")
	#define BACKUPTIME_ABT_REG_PAGE _T("http://www.cezeo.ru/purchase/backuptime/?r3=backuptime17")
	#define BACKUPTIME_ABT_CORP_PAGE _T("http://www.cezeo.ru/?r3=backuptime17")
	#define BACKUPTIME_SUPPORT _T("mailto:backuptime@cezeoru?subject=About %s")
	#define BACKUPTIME_URL_CORP _T("www.cezeo.ru")
	#define BACKUPTIME_URL_WEB _T("http://www.cezeo.ru/products/backuptime/")
	#define BACKUPTIME_URL_EMAIL _T("backuptime@cezeo.ru")

	#define BACKUPTIME_URL_BUILD_NUMBER _T("http://www.cezeo.ru/files/backuptime.build")
	#define BACKUPTIME_URL_INFO_FILE _T("http://www.cezeo.ru/files/backuptime.info")
	#define BACKUPTIME_URL_SETUP_FILE _T("http://www.cezeo.ru/downloads/backuptime.exe?event3=backuptime17")

#endif
#ifdef VERSION_ENG
	#define BACKUPTIME_INFO_PAGE _T("http://www.cezeo.com/products/backuptime/?r3=backuptime17")
	#define BACKUPTIME_REG_PAGE _T("http://www.cezeo.com/purchase/backuptime/?r3=backuptime17")
	#define BACKUPTIME_ABT_INFO_PAGE _T("http://www.cezeo.com/products/backuptime/?r3=backuptime17abt")
	#define BACKUPTIME_ABT_REG_PAGE _T("http://www.cezeo.com/purchase/backuptime/?r3=backuptime17")
	#define BACKUPTIME_ABT_CORP_PAGE _T("http://www.cezeo.com/?r3=backuptime17")
	#define BACKUPTIME_SUPPORT _T("mailto:backuptime@cezeo.com?subject=About %s")
	#define BACKUPTIME_URL_CORP _T("www.cezeo.com")
	#define BACKUPTIME_URL_WEB _T("www.backuptime.com")
	#define BACKUPTIME_URL_EMAIL _T("backuptime@cezeo.com")

	#define BACKUPTIME_URL_BUILD_NUMBER _T("http://www.cezeo.com/files/backuptime.build")
	#define BACKUPTIME_URL_INFO_FILE _T("http://www.cezeo.com/files/backuptime.info")
	#define BACKUPTIME_URL_SETUP_FILE _T("http://www.cezeo.com/downloads/backuptime.exe?event3=backuptime17")

#endif

//	BACKUPTIME_ABT_REG_PAGE _T("http://www.regnow.com/softsell/nph-softsell.cgi?item=3452-8&affiliate=5300")


