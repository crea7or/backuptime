// Document modified at : Tuesday, October 18, 2005 10:44:04 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEUpdaterService.h: interface for the CEUpdaterService class.
#pragma once

class CEUpdaterService
{
public:
  CEUpdaterService();
  virtual ~CEUpdaterService();

  void CheckForUpdates();

  static DWORD WINAPI DownloadUpdateThread( LPVOID lp_voidParam );

  //	BOOL StartDownloadThread();

protected:

  BOOL m_boolShutdownDownloadUpdateThread;
  HANDLE m_hDownloadUpdateThread;

};

typedef CEUpdaterService* LPUPDATERSERVICE;
