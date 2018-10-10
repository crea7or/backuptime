// Document modified at : Thursday, May 13, 2010 9:15:40 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEImages.cpp: implementation of the CEImages class.
#include "stdafx.h"
#include "resource.h"
#include "CEImages.h"

CEImages::CEImages()
{
  HICON l_hiIcon;
  m_mfcSmallImageList.Create( 16, 16, ILC_COLOR32 | ILC_MASK, 24, 32 );
  m_hiMainIcon = AfxGetApp()->LoadIcon( IDR_MAINFRAME );

  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_EVENTS );
  m_mfcSmallImageList.Add( l_hiIcon ); // 0
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_SCHEDULES );
  m_mfcSmallImageList.Add( l_hiIcon ); // 0
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_EVENT_TIME );
  m_mfcSmallImageList.Add( l_hiIcon ); // 0
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_EVENT_SYSTEM );
  m_mfcSmallImageList.Add( l_hiIcon ); // 0
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_SCHEDULE );
  m_mfcSmallImageList.Add( l_hiIcon ); // 4
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_ACTION );
  m_mfcSmallImageList.Add( l_hiIcon ); // 4
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_ACTIONS );
  m_mfcSmallImageList.Add( l_hiIcon ); // 4
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_MESSAGES );
  m_mfcSmallImageList.Add( l_hiIcon ); // 4
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_INFO );
  m_mfcSmallImageList.Add( l_hiIcon ); // 4
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_QUESTION );
  m_mfcSmallImageList.Add( l_hiIcon ); // 4
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_WARNING );
  m_mfcSmallImageList.Add( l_hiIcon ); // 4
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_ERROR );
  m_mfcSmallImageList.Add( l_hiIcon ); // 4
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_FOLDER );
  m_mfcSmallImageList.Add( l_hiIcon ); // 4
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_FOLDER_DYNAMIC );
  m_mfcSmallImageList.Add( l_hiIcon ); // 4
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_FOLDER_CUSTOM );
  m_mfcSmallImageList.Add( l_hiIcon ); // 4
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_FILTER );
  m_mfcSmallImageList.Add( l_hiIcon ); // 4
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_SCHEDULE_GRAY );
  m_mfcSmallImageList.Add( l_hiIcon ); // 4
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_FTP_FOLDER );
  m_mfcSmallImageList.Add( l_hiIcon ); // 4
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_FTP_SERVER );
  m_mfcSmallImageList.Add( l_hiIcon ); // 4


  m_hiTrayOn = HICON( LoadImage( AfxGetInstanceHandle(), MAKEINTRESOURCE( IDI_ICON_TRAY_ON ), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR ));
  m_hiTrayOff = HICON( LoadImage( AfxGetInstanceHandle(), MAKEINTRESOURCE( IDI_ICON_TRAY_OFF ), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR ));

}

CEImages::~CEImages()
{}


HICON CEImages::GetIconTray( const BOOL l_boolOn ) const
{
  if ( l_boolOn )
  {
    return m_hiTrayOn;
  }
  else
  {
    return m_hiTrayOff;
  }
}

HICON CEImages::GetIconMain() const
{
  return m_hiMainIcon;
}

CImageList* CEImages::GetSmallImagesList()
{
  return &m_mfcSmallImageList;
}
