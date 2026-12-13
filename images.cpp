// Document modified at : Thursday, May 13, 2010 9:15:40 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEImages.cpp: implementation of the CEImages class.
#include "stdafx.h"
#include "resource.h"
#include "images.h"

Images::Images()
{
  HICON l_hiIcon;
  m_mfcSmallImageList.Create( 16, 16, ILC_COLOR32 | ILC_MASK, 24, 32 );
  m_hiMainIcon = AfxGetApp()->LoadIcon( IDR_MAINFRAME );

  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_EVENTS );
  m_mfcSmallImageList.Add( l_hiIcon ); // 0
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_SCHEDULES );
  m_mfcSmallImageList.Add( l_hiIcon ); // 1
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_EVENT_TIME );
  m_mfcSmallImageList.Add( l_hiIcon ); // 2
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_EVENT_SYSTEM );
  m_mfcSmallImageList.Add( l_hiIcon ); // 3
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_SCHEDULE );
  m_mfcSmallImageList.Add( l_hiIcon ); // 4
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_ACTION );
  m_mfcSmallImageList.Add( l_hiIcon ); // 5
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_ACTIONS );
  m_mfcSmallImageList.Add( l_hiIcon ); // 6
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_MESSAGES );
  m_mfcSmallImageList.Add( l_hiIcon ); // 7
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_INFO );
  m_mfcSmallImageList.Add( l_hiIcon ); // 8
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_QUESTION );
  m_mfcSmallImageList.Add( l_hiIcon ); // 9
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_WARNING );
  m_mfcSmallImageList.Add( l_hiIcon ); // 10
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_ERROR );
  m_mfcSmallImageList.Add( l_hiIcon ); // 11
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_FOLDER );
  m_mfcSmallImageList.Add( l_hiIcon ); // 12
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_FOLDER_DYNAMIC );
  m_mfcSmallImageList.Add( l_hiIcon ); // 13
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_FOLDER_CUSTOM );
  m_mfcSmallImageList.Add( l_hiIcon ); // 14
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_FILTER );
  m_mfcSmallImageList.Add( l_hiIcon ); // 15
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_SCHEDULE_GRAY );
  m_mfcSmallImageList.Add( l_hiIcon ); // 16
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_EVENT_DEVICE );
  m_mfcSmallImageList.Add( l_hiIcon ); // 17
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_DONE );
  m_mfcSmallImageList.Add( l_hiIcon ); // 18
  l_hiIcon = AfxGetApp()->LoadIcon( IDI_ICON_FAILED );
  m_mfcSmallImageList.Add( l_hiIcon ); // 19

  m_hiTrayOn = HICON( LoadImage( AfxGetInstanceHandle(), MAKEINTRESOURCE( IDI_ICON_TRAY_ON ), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR ));
  m_hiTrayOff = HICON( LoadImage( AfxGetInstanceHandle(), MAKEINTRESOURCE( IDI_ICON_TRAY_OFF ), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR ));
}

Images::~Images()
{}

HICON Images::GetIconTray( const BOOL l_boolOn ) const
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

HICON Images::GetIconMain() const
{
  return m_hiMainIcon;
}

CImageList* Images::GetSmallImagesList()
{
  return &m_mfcSmallImageList;
}
