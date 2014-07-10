// Document modified at : Wednesday, July 09, 2014 7:08:43 PM , by user : Pavel Sokolov , from computer : XPDEVELOPMENT
// CESettingsRunTime.h: interface for the CESettingsRunTime class.
#pragma once

#include "CESettings.h"

class CESettingsRunTime : public CESettings  
{
public:
	CESettingsRunTime();
	virtual ~CESettingsRunTime();

	virtual BOOL SaveSettings();
	virtual BOOL LoadSettings();

	//RunTime
	OSVERSIONINFO m_stOSVersionInfo;
	BOOL m_boolSystemNT;
	CFont* mp_cDialogFont;
	CString m_csAppPath;
	CString m_csComputerName;
	CString m_csUserName;
	CString m_csUserDataFolder;
	HWND m_hSystemTrayWnd;
	DWORD m_dwordRegNumber;
	DWORD m_dwordRegType;
	CString m_csRegInfo;
	int m_intTotal;
	int m_intLeft;
	LPSTR mp_strHardwareID;
	CString m_csID;
	CString m_csExePath;
	CString m_csMyDocumentsPath;
	BOOL m_boolPrivelegiesForShutdown;
	BOOL m_boolSilentForShutdown;

	BOOL m_boolWindows8andLater;


protected:

	BOOL CreateFoldersDebug();
	BOOL CreateFoldersRetail();

};
