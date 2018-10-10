// Document modified at : Thursday, April 20, 2017 3:42:15 AM , by user : Pavel , from computer : CREA7OR
// BackUpDlg.cpp : implementation file
#include "stdafx.h"
#include "BackUpDlg.h"
#include "CESettingsDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define THIS_WND	0x03

DWORD gControls003[] =
{
  0x0310, IDC_03_BUTTON_NEW,
  0x0311, IDC_03_BUTTON_RUNNOW,
  0x0312, IDC_03_BUTTON_SETTING,
  0
};

DWORD gToolTips003[] =
{
  0xA301, IDC_03_BUTTON_NEW,
  0xA302, IDC_03_BUTTON_EDIT,
  0xA303, IDC_03_BUTTON_DELETE,
  0xA304, IDC_03_BUTTON_RUNNOW,
  0xA305, IDC_03_BUTTON_SETTING,
  0xA306, IDC_03_BUTTON_HELP,
  0xA307, IDC_03_BUTTON_ABOUT,
  0xA308, IDC_03_STATIC_STATUS,
  0
};

#include "CEUpdaterDlg.h"


CBackUpDlg::CBackUpDlg( CWnd* pParent /*=NULL*/ ) : CEResizeDialog( CBackUpDlg::IDD, pParent )
{
  m_boolMainWindow = TRUE;
  SetWindowSettingsStructure( &Core()->GetWindowsSet()->m_stMainWindow );
  //{{AFX_DATA_INIT( CBackUpDlg )
  //}}AFX_DATA_INIT
  m_boolAllowTimer = TRUE;
  mp_dwordToolTips = gToolTips003;

  m_dwordSelectedListCtrl = 0;
  m_boolAccessMessages = FALSE;

  m_ceUpdaterService.CheckForUpdates();
}

void CBackUpDlg::DoDataExchange( CDataExchange* pDX )
{
  CEResizeDialog::DoDataExchange( pDX );
  //{{AFX_DATA_MAP( CBackUpDlg )
  DDX_Control( pDX, IDC_03_BUTTON_SETTING, m_ctrlButtonSettings );
  DDX_Control( pDX, IDC_03_BUTTON_RUNNOW, m_ctrlButtonRun );
  DDX_Control( pDX, IDC_03_BUTTON_HELP, m_ctrlButtonHelp );
  DDX_Control( pDX, IDC_03_BUTTON_NEW, m_ctrlButtonNew );
  DDX_Control( pDX, IDC_03_BUTTON_EDIT, m_ctrlButtonEdit );
  DDX_Control( pDX, IDC_03_BUTTON_DELETE, m_ctrlButtonDelete );
  DDX_Control( pDX, IDC_03_BUTTON_ABOUT, m_ctrlButtonAbout );
  //	DDX_Control( pDX, IDC_03_LIST, m_mfcListCtrl );

  DDX_Control( pDX, IDC_03_LIST_SCHEDULES, m_mfcListCtrlSchedules );
  DDX_Control( pDX, IDC_03_LIST_ACTIONS, m_mfcListCtrlActions );
  DDX_Control( pDX, IDC_03_LIST_LOG, m_mfcListCtrlLog );

  DDX_Control( pDX, IDC_03_TAB_MAIN, m_mfcTabCtrl );
  //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP( CBackUpDlg, CEResizeDialog )
  //{{AFX_MSG_MAP( CBackUpDlg )
//	ON_WM_ERASEBKGND()
ON_WM_PAINT()
ON_BN_CLICKED( IDC_03_BUTTON_NEW, OnButtonNew )
ON_BN_CLICKED( IDC_03_BUTTON_ABOUT, OnButtonAbout )
ON_NOTIFY( TCN_SELCHANGE, IDC_03_TAB_MAIN, OnSelectChangeTab )
ON_BN_CLICKED( IDC_03_BUTTON_EDIT, OnButtonEdit )
ON_WM_TIMER()

ON_NOTIFY( NM_DBLCLK, IDC_03_LIST_SCHEDULES, OnDblClickList )
ON_NOTIFY( LVN_ITEMCHANGED, IDC_03_LIST_SCHEDULES, OnChangedListItem )
ON_NOTIFY( NM_RCLICK, IDC_03_LIST_SCHEDULES, OnRclickList )

ON_NOTIFY( NM_DBLCLK, IDC_03_LIST_ACTIONS, OnDblClickList )
ON_NOTIFY( LVN_ITEMCHANGED, IDC_03_LIST_ACTIONS, OnChangedListItem )
ON_NOTIFY( NM_RCLICK, IDC_03_LIST_ACTIONS, OnRclickList )

ON_NOTIFY( NM_DBLCLK, IDC_03_LIST_LOG, OnDblClickList )
ON_NOTIFY( LVN_ITEMCHANGED, IDC_03_LIST_LOG, OnChangedListItem )
ON_NOTIFY( NM_RCLICK, IDC_03_LIST_LOG, OnRclickList )


ON_BN_CLICKED( IDC_03_BUTTON_DELETE, OnButtonDelete )
ON_BN_CLICKED( IDC_03_BUTTON_RUNNOW, OnButtonRunnow )
ON_BN_CLICKED( IDC_03_BUTTON_SETTING, OnButtonSetting )
ON_BN_CLICKED( IDC_03_BUTTON_HELP, OnButtonHelp )
ON_WM_QUERYENDSESSION()
//}}AFX_MSG_MAP
END_MESSAGE_MAP()


BOOL CBackUpDlg::OnInitDialog()
{
  CEResizeDialog::OnInitDialog();

  m_ctrlButtonSettings.SetIcon( IDI_TOOLBAR_SETTINGS );
  m_ctrlButtonRun.SetIcon( IDI_TOOLBAR_RUN );
  m_ctrlButtonHelp.SetIcon( IDI_TOOLBAR_HELP );
  m_ctrlButtonNew.SetIcon( IDI_TOOLBAR_NEW );
  m_ctrlButtonEdit.SetIcon( IDI_TOOLBAR_EDIT );
  m_ctrlButtonDelete.SetIcon( IDI_TOOLBAR_DELETE );
  m_ctrlButtonAbout.SetIcon( IDI_TOOLBAR_ABOUT );

  m_mfcTabCtrl.SetImageList( Core()->GetImages()->GetSmallImagesList());

  CString l_csString;
  TCITEM l_stTcItem;
  l_stTcItem.mask = TCIF_TEXT | TCIF_IMAGE;
  Core()->GetLanguage()->GetString( 0x03, 0x00, &l_csString );
  l_stTcItem.pszText = LPTSTR( LPCTSTR( l_csString ));
  l_stTcItem.iImage = ICON_SCHEDULES;
  m_mfcTabCtrl.InsertItem( 0, &l_stTcItem );
  Core()->GetLanguage()->GetString( 0x03, 0x01, &l_csString );
  l_stTcItem.pszText = LPTSTR( LPCTSTR( l_csString ));
  l_stTcItem.iImage = ICON_ACTIONS;
  m_mfcTabCtrl.InsertItem( 1, &l_stTcItem );
  Core()->GetLanguage()->GetString( 0x03, 0x02, &l_csString );
  l_stTcItem.pszText = LPTSTR( LPCTSTR( l_csString ));
  l_stTcItem.iImage = ICON_MESSAGES;
  m_mfcTabCtrl.InsertItem( 2, &l_stTcItem );


  Core()->GetSchedules()->AddListCtrlColumns( &m_mfcListCtrlSchedules, FALSE );
  Core()->GetSchedules()->AddItemsToListCtrl( &m_mfcListCtrlSchedules );

  Core()->GetActions()->AddListCtrlColumns( &m_mfcListCtrlActions, FALSE );
  Core()->GetActions()->AddItemsToListCtrl( &m_mfcListCtrlActions );

  Core()->GetMessages()->AddListCtrlColumns( &m_mfcListCtrlLog, FALSE );
  Core()->GetMessages()->AddItemsToListCtrl( &m_mfcListCtrlLog );


  ChangeTab( 0 );

  m_intTimer = SetTimer( 0, 500, NULL );

  Core()->GetLanguage()->PrintActiveLanguage();
  Core()->GetLanguage()->GetString( 0x00, 0x0B, &l_csString ); // startup
  Core()->GetMessages()->AddMessage( l_csString );

  if ( !Core()->GetRunTimeSet()->m_boolPrivelegiesForShutdown )
  {
    Core()->GetLanguage()->GetString( 0x00, 0x28, &l_csString ); // startup
    Core()->GetMessages()->AddMessage( l_csString, MICON_ERROR );
  }

  if ( Core()->GetInterfaceSet()->m_boolSystemTray )
  {
    m_boolTrayIconType = FALSE;
    Tray( NIM_ADD, Core()->GetImages()->GetIconTray( m_boolTrayIconType ), BACKUPTIME );
  }

  if ( Core()->GetInterfaceSet()->m_boolRunMinimised )
  {
    WndMinimize();
  }
  else
  {
    WndShow();
  }

  Core()->GetLanguage()->OnInitWindow( this, gControls003 );


  m_boolAccessMessages = TRUE;

  //	REG_CRYPT_BEGIN
  //	if ( Core()->GetRunTimeSet()->m_dwordRegType != 255 )
  //	{
  //		m_ceProtectionMailSlot.CreateReceiver();
  //	}
  //	REG_CRYPT_END

  return TRUE;
}
/*
BOOL CBackUpDlg::OnEraseBkgnd( CDC* pDC )
{
    CRect bgRect;
  pDC->GetClipBox( &bgRect );
  pDC->FillSolidRect( &bgRect, GetSysColor( COLOR_3DFACE ));
    return TRUE;
}
*/
void CBackUpDlg::OnSelectChangeTab( NMHDR* pNMHDR, LRESULT* pResult )
{
  int l_intSelected = TabCtrl_GetCurSel( pNMHDR->hwndFrom );
  ChangeTab( l_intSelected );
  *pResult = 0;
}

void CBackUpDlg::ChangeTab( const int l_intSelected )
{
  //	m_mfcListCtrl.SetRedraw( FALSE );

  //	m_mfcListCtrl.EnableScrollBarCtrl( SB_BOTH, FALSE );
  //	m_mfcListCtrl.DeleteAllColumns();
  //	m_mfcListCtrl.DeleteAllItems();


  switch ( l_intSelected )
  {
    case 0:
      EnableControl( TRUE, IDC_03_BUTTON_NEW );

      m_mfcListCtrlActions.ShowWindow( SW_HIDE );
      m_mfcListCtrlLog.ShowWindow( SW_HIDE );
      m_mfcListCtrlSchedules.ShowWindow( SW_SHOW );

      m_dwordSelectedListCtrl = 0;

      //		Core()->GetSchedules()->AddListCtrlColumns( GetCurrentListCtrl() , FALSE );
      //		Core()->GetSchedules()->AddItemsToListCtrl(  GetCurrentListCtrl());

      break;
    case 1:
      EnableControl( FALSE, IDC_03_BUTTON_NEW );

      m_mfcListCtrlLog.ShowWindow( SW_HIDE );
      m_mfcListCtrlSchedules.ShowWindow( SW_HIDE );
      m_mfcListCtrlActions.ShowWindow( SW_SHOW );

      m_dwordSelectedListCtrl = 1;


      //		Core()->GetActions()->AddListCtrlColumns( GetCurrentListCtrl() , FALSE );
      //		Core()->GetActions()->AddItemsToListCtrl(  GetCurrentListCtrl());


      break;
    case 2:
      EnableControl( FALSE, IDC_03_BUTTON_NEW );


      m_mfcListCtrlSchedules.ShowWindow( SW_HIDE );
      m_mfcListCtrlActions.ShowWindow( SW_HIDE );
      m_mfcListCtrlLog.ShowWindow( SW_SHOW );

      m_dwordSelectedListCtrl = 2;

      //		Core()->GetMessages()->AddListCtrlColumns( GetCurrentListCtrl() , FALSE );
      //		Core()->GetMessages()->AddItemsToListCtrl(  GetCurrentListCtrl());
      int l_intCount = m_mfcListCtrlLog.GetItemCount();
      if ( l_intCount > 0 )
      {
        m_mfcListCtrlLog.EnsureVisible( l_intCount - 1, FALSE );
      }
      break;
  };

  ChangeListSelection();
  //	m_mfcListCtrl.SetRedraw( TRUE );      // turn drawing back on

  GetCurrentListCtrl()->CheckColumnsWidth();
  GetCurrentListCtrl()->Invalidate();         // to guarantee repaint
  GetCurrentListCtrl()->UpdateWindow();       // repaint now ( optional )

}

CEListCtrl* CBackUpDlg::GetCurrentListCtrl()
{
  CEListCtrl* lp_ctrlCurrentList;

  if ( m_dwordSelectedListCtrl == 0 )
  {
    lp_ctrlCurrentList = &m_mfcListCtrlSchedules;
  }
  else if ( m_dwordSelectedListCtrl == 1 )
  {
    lp_ctrlCurrentList = &m_mfcListCtrlActions;
  }
  else
  {
    lp_ctrlCurrentList = &m_mfcListCtrlLog;
  }

  return lp_ctrlCurrentList;
}



void CBackUpDlg::TrayRightClick()
{
  switch ( Core()->GetLanguage()->ShowMenu( 0xF0, this ))
  {
    case 1:
      ShowAboutBox();
      break;
    case 3:
      WndShow();
      break;
    case 4:
      WndResetPosition();
      break;
    case 6:
      OnCancel();
      break;
  }
}

void CBackUpDlg::ChangeListSelection()
{
  if ( CEAbstractContainer::IsSelectedReadOnly( GetCurrentListCtrl()))
  {
    EnableControl( FALSE, IDC_03_BUTTON_EDIT );
    EnableControl( FALSE, IDC_03_BUTTON_DELETE );
  }
  else
  {
    EnableControl( TRUE, IDC_03_BUTTON_EDIT );
    EnableControl( TRUE, IDC_03_BUTTON_DELETE );
  }
  EnableControl( Core()->GetSchedules()->IsActive( GetCurrentListCtrl()), IDC_03_BUTTON_RUNNOW );
}

//#include "CEFtpFolderDynamicDlg.h"

void CBackUpDlg::OnButtonNew()
{
  //	CEFolderDynamic l_cd;
  //	CEFtpFolderDynamicDlg dlg( &l_cd );
  //	dlg.DoModal();

  if ( m_mfcTabCtrl.GetCurSel() == 0 )
  {
    //	if ( Core()->GetInterfaceSet()->m_boolSimpleScheduleCreation )
    //	{
        //LPSCHEDULE lp_ceNewSchedule = new CESchedule;




    //	}
  //		else
  //		{
    Core()->GetSchedules()->AddNew( TYPE_SCHEDULE, 0, GetCurrentListCtrl());
    //		Core()->GetSchedules()->AddItemsToListCtrl(  GetCurrentListCtrl() , TRUE );
  //		}
    Core()->SaveSettings();
  };
}


void CBackUpDlg::OnButtonAbout()
{
  ShowAboutBox();
}

void CBackUpDlg::OnButtonEdit()
{
  switch ( m_mfcTabCtrl.GetCurSel())
  {
    case 0:
      Core()->GetSchedules()->EditEntry( GetCurrentListCtrl());
      Core()->SaveSettings();
      break;
    case 2:
      Core()->GetMessages()->EditEntry( GetCurrentListCtrl());
      break;
  };
}

void CBackUpDlg::OnButtonDelete()
{
  if ( m_mfcTabCtrl.GetCurSel() == 0 )
  {
    Core()->GetSchedules()->DeleteEntryPlus( GetCurrentListCtrl());
    Core()->SaveSettings();
  };
}

void CBackUpDlg::OnDblClickList( NMHDR* /*pNMHDR*/, LRESULT* pResult )
{
  OnButtonEdit();
  *pResult = 0;
}


void CBackUpDlg::OnPaint()
{
  if ( IsIconic())
  {
    CPaintDC dc( this ); // device context for painting

    SendMessage( WM_ICONERASEBKGND, ( WPARAM )dc.GetSafeHdc(), 0 );

    // Center icon in client rectangle
    int cxIcon = GetSystemMetrics( SM_CXICON );
    int cyIcon = GetSystemMetrics( SM_CYICON );
    CRect rect;
    GetClientRect( &rect );
    int x = ( rect.Width() - cxIcon + 1 ) / 2;
    int y = ( rect.Height() - cyIcon + 1 ) / 2;

    // Draw the icon
    dc.DrawIcon( x, y, Core()->GetMainIcon());
  }
  else
  {

    CDialog::OnPaint();
  }
}

void CBackUpDlg::ReCalculateLayout()
{
  CRect l_mfcRectCtrl;
  //	CWnd* lp_mfcWnd;

  int l_intDx, l_intDy;
  GetNewOffset( l_intDx, l_intDy );

  MoveSizeSize( IDC_03_TAB_MAIN, l_intDx, l_intDy );
  //	MoveSizeSize( IDC_03_LIST , l_intDx, l_intDy );

  MoveSizeSize( IDC_03_LIST_SCHEDULES, l_intDx, l_intDy );
  MoveSizeSize( IDC_03_LIST_ACTIONS, l_intDx, l_intDy );
  MoveSizeSize( IDC_03_LIST_LOG, l_intDx, l_intDy );

  MoveSizeTopWidth( IDC_03_STATIC_STATUS, l_intDy, l_intDx );
  MoveSizeLeft( IDC_03_STATIC_SEPARATOR, l_intDx );
  MoveSizeLeft( IDC_03_BUTTON_HELP, l_intDx );
  MoveSizeLeft( IDC_03_BUTTON_ABOUT, l_intDx );

  MoveSizeWidth( IDC_03_STATIC_TOOLBAR, l_intDx );
  MoveSizeWidth( IDC_03_STATIC_TOOLBAR2, l_intDx );

  //	lp_mfcWnd = GetAddControl( IDC_03_STATIC_TOOLBAR , &l_mfcRectCtrl );
  //	lp_mfcWnd->SetWindowPos( NULL , l_mfcRectCtrl.left, l_mfcRectCtrl.top , l_mfcRectCtrl.Width() + l_intDx, l_mfcRectCtrl.Height(), SWP_NOCOPYBITS );

  InvalidateAllControls();

  /*
    HDWP l_hdwpWindow = BeginDeferWindowPos( 7 );
    if ( l_hdwpWindow != NULL )
    {
      MoveSizeDefer( l_hdwpWindow, IDC_03_TAB_MAIN, 0, 0, l_intDx, l_intDy );
      MoveSizeDefer( l_hdwpWindow, IDC_03_LIST, 0, 0, l_intDx, l_intDy );
      MoveSizeDefer( l_hdwpWindow, IDC_03_STATIC_STATUS, 0, l_intDy, l_intDx, 0 );
      MoveSizeDefer( l_hdwpWindow, IDC_03_STATIC_SEPARATOR, l_intDx, 0, 0, 0 );
      MoveSizeDefer( l_hdwpWindow, IDC_03_BUTTON_HELP, l_intDx, 0, 0, 0 );
      MoveSizeDefer( l_hdwpWindow, IDC_03_BUTTON_ABOUT, l_intDx, 0, 0, 0 );
      MoveSizeDefer( l_hdwpWindow, IDC_03_STATIC_TOOLBAR, 0, 0, l_intDx, 0 , SWP_NOZORDER | SWP_NOCOPYBITS);

      EndDeferWindowPos( l_hdwpWindow );
    }
  */
}

void CBackUpDlg::OnTimer( UINT nIDEvent )
{
  if ( m_boolAllowTimer )
  {
    m_boolAllowTimer = FALSE;
    SYSTEMTIME l_stSystemTime;
    CTime l_mfcTimeNow;
    l_mfcTimeNow = CTime::GetCurrentTime();
    l_mfcTimeNow.GetAsSystemTime( l_stSystemTime );
    l_stSystemTime.wSecond = 0;
    l_stSystemTime.wMilliseconds = 0;
    CTime l_mfcTimeCheck( l_stSystemTime );

    Core()->GetSchedules()->Check( &l_mfcTimeCheck );

    Core()->GetWorks()->FreeMemory();

    CString l_csTemp, l_csMessage;
    Core()->GetLanguage()->GetString( 0x00, 0x0E, &l_csTemp ); // Status bar info
    l_csMessage.Format( l_csTemp, Core()->GetSchedules()->GetEntriesCount(), Core()->GetActiveWorksCount());
    l_csMessage = _T( " " ) + l_csMessage;
    SetDlgItemText( IDC_03_STATIC_STATUS, l_csMessage );

    if ( Core()->GetInterfaceSet()->m_boolSystemTray )
    {
      HWND l_hWndTray = ::FindWindow( _T( "Shell_TrayWnd" ), _T( "" ));
      if ( Core()->GetRunTimeSet()->m_hSystemTrayWnd != l_hWndTray )
      {
        m_boolTrayIconType = FALSE;
        m_boolSystemTray = FALSE;
        Tray( NIM_ADD, Core()->GetImages()->GetIconTray( m_boolTrayIconType ), BACKUPTIME );
        Core()->GetRunTimeSet()->m_hSystemTrayWnd = l_hWndTray;
      }
      if ( Core()->GetActiveWorksCount() > 0 )
      {
        if ( !m_boolTrayIconType )
        {
          m_boolTrayIconType = TRUE;
          Tray( NIM_MODIFY, Core()->GetImages()->GetIconTray( m_boolTrayIconType ), BACKUPTIME );
        }
      }
      else
      {
        if ( m_boolTrayIconType )
        {
          m_boolTrayIconType = FALSE;
          Tray( NIM_MODIFY, Core()->GetImages()->GetIconTray( m_boolTrayIconType ), BACKUPTIME );
        }
      }
    }

    /*
    REG_CRYPT_BEGIN
    if ( Core()->GetRunTimeSet()->m_dwordRegType != 255 )
    {
      CEMailSlotMessage l_ceMessage;
      BOOL l_boolMessage;
      int l_intCount = 50;
      do
      {
        l_boolMessage = m_ceProtectionMailSlot.Receive( &l_ceMessage );
        if ( l_boolMessage )
        {
          if ( Core()->GetRunTimeSet()->m_csComputerName.CompareNoCase( l_ceMessage.GetFrom()) != 0 )
          {
            if ( Core()->GetRunTimeSet()->m_csID.CompareNoCase( l_ceMessage.GetMessage()) == 0 )
            {
              LPENTRY lp_ceEntry = Core()->GetSchedules()->GetFirstEntry();
              while( lp_ceEntry != NULL )
              {
                lp_ceEntry->SetActive( FALSE );
                lp_ceEntry = Core()->GetSchedules()->GetNextEntry();
              };
              WndShow();
              Core()->GetLanguage()->Warning( 0x09 );
            }
          }
          l_intCount--;
          if ( l_intCount == 0 )
          {
            break;
          }
        }
      }while( l_boolMessage );
    }
    REG_CRYPT_END
    */

    m_boolAllowTimer = TRUE;
  }


  if ( m_boolAccessMessages )
  {
    Core()->GetMessages()->GetCriticalSection()->Enter();

    if ( Core()->GetMessages()->IsUpdated())
    {
      Core()->GetMessages()->CleanUp( &m_mfcListCtrlLog );
      Core()->GetMessages()->AutoAdd( &m_mfcListCtrlLog );
    }

    Core()->GetMessages()->GetCriticalSection()->Exit();
  }




  CEResizeDialog::OnTimer( nIDEvent );
}

void CBackUpDlg::OnChangedListItem( NMHDR* /*pNMHDR*/, LRESULT* pResult )
{
  ChangeListSelection();
  *pResult = 0;
}

void CBackUpDlg::OnButtonRunnow()
{
  LPSCHEDULE lp_ceSchedule = dynamic_cast< LPSCHEDULE >( CEAbstractContainer::GetEntryFromList( GetCurrentListCtrl()));
  if ( lp_ceSchedule != NULL )
  {
    CString l_csText, l_csMessage;
    Core()->GetLanguage()->GetString( 0x00, 0x0D, &l_csText );
    l_csMessage.Format( l_csText, lp_ceSchedule->GetAlias());
    Core()->GetMessages()->AddMessage( l_csMessage, MICON_WARNING );
    lp_ceSchedule->StartActions();
    Core()->SaveSettings();
  }
}

void CBackUpDlg::OnButtonSetting()
{
  CESettingsDlg l_mfcSettingsDlg;
  BOOL l_boolTray = Core()->GetInterfaceSet()->m_boolSystemTray;
  if ( l_mfcSettingsDlg.DoModal() == IDOK )
  {
    if ( l_boolTray != Core()->GetInterfaceSet()->m_boolSystemTray )
    {
      if ( Core()->GetInterfaceSet()->m_boolSystemTray )
      {
        m_boolTrayIconType = FALSE;
        Tray( NIM_ADD, Core()->GetImages()->GetIconTray( m_boolTrayIconType ), BACKUPTIME );
      }
      else
      {
        Tray( NIM_DELETE, Core()->GetImages()->GetIconTray( m_boolTrayIconType ), BACKUPTIME );
      }
    }
    Core()->SaveSettings();
  }
}

void CBackUpDlg::OnButtonHelp()
{
  //	HtmlHelp( GetDesktopWindow()->m_hWnd,_T("backuptime.chm::/html/main-window.html>default"), HH_DISPLAY_TOPIC, NULL );
  ShellExecute( GetDesktopWindow()->m_hWnd, _T( "open" ), _T( "HH.EXE" ), _T( "ms-its:backuptime.chm::/html/main-window.html" ), NULL, SW_SHOWDEFAULT );
}

BOOL CBackUpDlg::PreTranslateMessage( MSG* pMsg )
{
  if ( pMsg->message == WM_KEYDOWN )
  {
    if ( pMsg->wParam == VK_ESCAPE )
    {
      WndMinimize();
      return TRUE;
    }
    if ( pMsg->wParam == VK_TAB )
    {
      return CEResizeDialog::PreTranslateMessage( pMsg );
    }
  }
  if ( pMsg->message == MSG_SHOWWINDOW )
  {
    WndShow();
    return TRUE;
  }
  return CEResizeDialog::PreTranslateMessage( pMsg );
}

void CBackUpDlg::OnOK()
{}

void CBackUpDlg::OnCancel()
{
  if (( !Core()->GetInterfaceSet()->m_boolAskForExit ) || ( Core()->GetLanguage()->Question( BYTE( 0x00 ))))
  {
    if ( OnExitDialog())
    {
      m_boolAccessMessages = FALSE;
      CEResizeDialog::OnCancel();
    }
  }
}

BOOL CBackUpDlg::OnExitDialog()
{
  m_boolAllowTimer = FALSE;
  if ( Core()->GetActiveWorksCount() > 0 )
  {
    if ( !Core()->GetRunTimeSet()->m_boolSilentForShutdown )
    {
      if ( !Core()->GetLanguage()->Question( BYTE( 0x02 )))
      {
        m_boolAllowTimer = TRUE;
        return FALSE;
      }
    }
  }

  KillTimer( m_intTimer );

  if ( Core()->GetInterfaceSet()->m_boolSystemTray )
  {
    Tray( NIM_DELETE, Core()->GetImages()->GetIconTray( FALSE ), BACKUPTIME );
  }

  CString l_csText;
  Core()->GetLanguage()->GetString( 0x00, 0x0C, &l_csText );
  Core()->GetMessages()->AddMessage( l_csText, MICON_INFO );
  Core()->SaveSettings();


  return TRUE;
}

BOOL CBackUpDlg::OnQueryEndSession()
{
  return OnExitDialog();
}

void CBackUpDlg::OnRclickList( NMHDR* /*pNMHDR*/, LRESULT* pResult )
{
  LPENTRY lp_ceEntry = CEAbstractContainer::GetEntryFromList( GetCurrentListCtrl());
  CMenu l_mfcMenu;
  l_mfcMenu.CreatePopupMenu();
  POINT l_stPoint;
  RECT l_stRect;
  GetCursorPos( &l_stPoint );
  int l_intSelected;
  if ( lp_ceEntry != NULL )
  {
    l_stPoint.y = 0;
    GetCurrentListCtrl()->GetWindowRect( &l_stRect );
    l_stPoint.y = l_stRect.top;
    GetCurrentListCtrl()->GetSelectedItem( l_intSelected );
    GetCurrentListCtrl()->GetItemRect( l_intSelected, &l_stRect, LVIR_LABEL );
    l_stPoint.y += l_stRect.bottom + 1;
  }
  l_intSelected = m_mfcTabCtrl.GetCurSel();

  switch ( l_intSelected )
  {
    case 0:
    {
      if ( Core()->GetLanguage()->GetMenu( 0xF1, &l_mfcMenu ))
      {
        CString l_csText;
        if ( lp_ceEntry == NULL )
        {
          l_mfcMenu.EnableMenuItem( 2, MF_GRAYED );
          l_mfcMenu.EnableMenuItem( 3, MF_GRAYED );
          l_mfcMenu.EnableMenuItem( 5, MF_GRAYED );
          l_mfcMenu.EnableMenuItem( 8, MF_GRAYED );
        }
        SetForegroundWindow();
        int l_intSelected = TrackPopupMenuEx( l_mfcMenu.GetSafeHmenu(), TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD, l_stPoint.x, l_stPoint.y, GetSafeHwnd(), NULL );
        if ( l_intSelected )
        {
          switch ( l_intSelected )
          {
            case 1:
              OnButtonNew();
              break;
            case 2:
              Core()->GetSchedules()->AddNewCopy( lp_ceEntry, GetCurrentListCtrl());
              Core()->SaveSettings();
              break;
            case 3:
              OnButtonEdit();
              break;
            case 5:
              OnButtonRunnow();
              break;
            case 6:
            {
              CString l_csMessage;
              LPSCHEDULE lp_ceSchedule = dynamic_cast< LPSCHEDULE >( Core()->GetSchedules()->GetFirstEntry());
              while ( lp_ceSchedule != NULL )
              {
                Core()->GetLanguage()->GetString( 0x00, 0x0D, &l_csText );
                l_csMessage.Format( l_csText, lp_ceSchedule->GetAlias());
                Core()->GetMessages()->AddMessage( l_csMessage, MICON_WARNING );
                lp_ceSchedule->StartActions();
                lp_ceSchedule = dynamic_cast< LPSCHEDULE >( Core()->GetSchedules()->GetNextEntry());
              }
              Core()->SaveSettings();
            }
            break;
            case 8:
              OnButtonDelete();
              break;
          }
        }
      }
    }

    break;
    case 1:
      break;
    case 2:
      break;
  };

  //	l_mfcMenu.Detach();
  //	DestroyMenu( l_hMenu );

  *pResult = 0;
}
