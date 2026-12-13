// Document modified at : Thursday, April 20, 2017 3:42:15 AM , by user : Pavel , from computer : CREA7OR
// backup_dialog.cpp : implementation file
#include "stdafx.h"
#include <algorithm>
#include "backup_dialog.h"
#include "settings_dialog.h"
#include "entry.h"
#include "event.h"
#include <Dbt.h>
#include <setupapi.h>

static const GUID GUID_DEVINTERFACE_LIST[] =
{
  // GUID_DEVINTERFACE_USB_DEVICE
  { 0xA5DCBF10, 0x6530, 0x11D2, { 0x90, 0x1F, 0x00, 0xC0, 0x4F, 0xB9, 0x51, 0xED } },

  // GUID_DEVINTERFACE_DISK
  { 0x53f56307, 0xb6bf, 0x11d0, { 0x94, 0xf2, 0x00, 0xa0, 0xc9, 0x1e, 0xfb, 0x8b } },

  // GUID_DEVINTERFACE_HID,
  //{ 0x4D1E55B2, 0xF16F, 0x11CF, { 0x88, 0xCB, 0x00, 0x11, 0x11, 0x00, 0x00, 0x30 } },

  // GUID_NDIS_LAN_CLASS
  //{ 0xad498944, 0x762f, 0x11d0, { 0x8d, 0xcb, 0x00, 0xc0, 0x4f, 0xc3, 0x35, 0x8c } }

  //// GUID_DEVINTERFACE_COMPORT
  //{ 0x86e0d1e0, 0x8089, 0x11d0, { 0x9c, 0xe4, 0x08, 0x00, 0x3e, 0x30, 0x1f, 0x73 } },

  //// GUID_DEVINTERFACE_SERENUM_BUS_ENUMERATOR
  //{ 0x4D36E978, 0xE325, 0x11CE, { 0xBF, 0xC1, 0x08, 0x00, 0x2B, 0xE1, 0x03, 0x18 } },

  //// GUID_DEVINTERFACE_PARALLEL
  //{ 0x97F76EF0, 0xF883, 0x11D0, { 0xAF, 0x1F, 0x00, 0x00, 0xF8, 0x00, 0x84, 0x5C } },

  //// GUID_DEVINTERFACE_PARCLASS
  //{ 0x811FC6A5, 0xF728, 0x11D0, { 0xA5, 0x37, 0x00, 0x00, 0xF8, 0x75, 0x3E, 0xD1 } }
};

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define THIS_WND	0x03
constexpr UINT MSG_JOB_HOST_REQUEST = WM_APP + 1;
constexpr UINT MSG_ACTIVE_JOBS_CHANGED = WM_APP + 2;
constexpr UINT_PTR SCHEDULE_TIMER = 1;
constexpr int STOP_JOB_ICON_SIZE = 12;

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

#include "updater_dialog.h"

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

CBackUpDlg::~CBackUpDlg()
{
  Core()->GetRunner()->SetHost( NULL );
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
  DDX_Control( pDX, IDC_03_LIST_SCHEDULES, m_mfcListCtrlSchedules );
  DDX_Control( pDX, IDC_03_LIST_ACTIONS, m_mfcListCtrlActions );
  DDX_Control( pDX, IDC_03_LIST_LOG, m_mfcListCtrlLog );
  DDX_Control( pDX, IDC_03_LIST_ACTIVE_JOBS, activeJobsList );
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
  ON_NOTIFY( NM_CUSTOMDRAW, IDC_03_LIST_ACTIVE_JOBS, OnDrawActiveJob )
  ON_NOTIFY( NM_CLICK, IDC_03_LIST_ACTIVE_JOBS, OnClickActiveJob )
  ON_BN_CLICKED( IDC_03_BUTTON_DELETE, OnButtonDelete )
  ON_BN_CLICKED( IDC_03_BUTTON_RUNNOW, OnButtonRunnow )
  ON_BN_CLICKED( IDC_03_BUTTON_SETTING, OnButtonSetting )
  ON_BN_CLICKED( IDC_03_BUTTON_HELP, OnButtonHelp )
  ON_MESSAGE( WM_DEVICECHANGE, OnDeviceChange )
  ON_MESSAGE( MSG_JOB_HOST_REQUEST, OnJobHostRequest )
  ON_MESSAGE( MSG_ACTIVE_JOBS_CHANGED, OnActiveJobsChanged )
  ON_WM_QUERYENDSESSION()
  //}}AFX_MSG_MAP
END_MESSAGE_MAP()


BOOL CBackUpDlg::OnInitDialog()
{
  CEResizeDialog::OnInitDialog();
  Core()->GetRunner()->SetHost( this );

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
  l_stTcItem.pszText = LPWSTR( LPCWSTR( l_csString ));
  l_stTcItem.iImage = ICON_SCHEDULES;
  m_mfcTabCtrl.InsertItem( 0, &l_stTcItem );
  Core()->GetLanguage()->GetString( 0x03, 0x01, &l_csString );
  l_stTcItem.pszText = LPWSTR( LPCWSTR( l_csString ));
  l_stTcItem.iImage = ICON_ACTIONS;
  m_mfcTabCtrl.InsertItem( 1, &l_stTcItem );
  Core()->GetLanguage()->GetString( 0x03, 0x03, &l_csString );
  l_stTcItem.pszText = LPWSTR( LPCWSTR( l_csString ));
  l_stTcItem.iImage = ICON_ACTION;
  m_mfcTabCtrl.InsertItem( 2, &l_stTcItem );
  Core()->GetLanguage()->GetString( 0x03, 0x02, &l_csString );
  l_stTcItem.pszText = LPWSTR( LPCWSTR( l_csString ));
  l_stTcItem.iImage = ICON_MESSAGES;
  m_mfcTabCtrl.InsertItem( 3, &l_stTcItem );

  stopJobIcon = static_cast<HICON>( ::LoadImage( AfxGetResourceHandle(), MAKEINTRESOURCE( IDI_ICON_FAILED ),
                                                IMAGE_ICON, STOP_JOB_ICON_SIZE, STOP_JOB_ICON_SIZE, LR_SHARED ) );
  UpdateActiveJobsGrid();
  activeJobsList.SetImageList( Core()->GetImages()->GetSmallImagesList(), LVSIL_SMALL );
  Core()->GetLanguage()->GetString( 0x03, 0x04, &l_csString );
  activeJobsList.InsertColumn( 0, l_csString );
  Core()->GetLanguage()->GetString( 0x03, 0x05, &l_csString );
  activeJobsList.InsertColumn( 1, l_csString );
  activeJobsList.InsertColumn( 2, L"" );
  ResizeActiveJobsColumns();

  Core()->GetSchedules()->AddListCtrlColumns( &m_mfcListCtrlSchedules, FALSE );
  Core()->GetSchedules()->AddItemsToListCtrl( &m_mfcListCtrlSchedules );
  Core()->GetActions()->AddListCtrlColumns( &m_mfcListCtrlActions, FALSE );
  Core()->GetActions()->AddItemsToListCtrl( &m_mfcListCtrlActions );
  Core()->GetMessages()->AddListCtrlColumns( &m_mfcListCtrlLog, FALSE );
  Core()->GetMessages()->AddItemsToListCtrl( &m_mfcListCtrlLog );

  ChangeTab( 0 );

  m_intTimer = SetTimer( SCHEDULE_TIMER, 900, NULL );

  Core()->GetLanguage()->PrintActiveLanguage();
  Core()->GetLanguage()->GetString( 0x00, 0x0B, &l_csString ); // startup
  Core()->GetMessages()->AddMessage( l_csString );

  if ( !Core()->GetRunTimeSet()->m_boolPrivelegiesForShutdown )
  {
    Core()->GetLanguage()->GetString( 0x00, 0x28, &l_csString ); // startup
    Core()->GetMessages()->AddMessage( l_csString, MICON_ERROR );
  }

  if ( Core()->GetInterfaceSet()->systemTrayIcon )
  {
    m_boolTrayIconType = FALSE;
    Tray( NIM_ADD, Core()->GetImages()->GetIconTray( m_boolTrayIconType ), BACKUPTIME );
  }

  if ( Core()->GetInterfaceSet()->runMinimized )
  {
    WndMinimize();
  }
  else
  {
    WndShow();
  }

  Core()->GetLanguage()->OnInitWindow( this, gControls003 );

  m_boolAccessMessages = TRUE;

  // register for device change notifications
  HDEVNOTIFY hDevNotify;
  DEV_BROADCAST_DEVICEINTERFACE NotificationFilter;
  ZeroMemory( &NotificationFilter, sizeof( NotificationFilter ) );
  NotificationFilter.dbcc_size = sizeof( DEV_BROADCAST_DEVICEINTERFACE );
  NotificationFilter.dbcc_devicetype = DBT_DEVTYP_DEVICEINTERFACE;
  for ( int i = 0; i < sizeof( GUID_DEVINTERFACE_LIST ) / sizeof( GUID ); i++ )
  {
    NotificationFilter.dbcc_classguid = GUID_DEVINTERFACE_LIST[ i ];
    hDevNotify = RegisterDeviceNotification( this->GetSafeHwnd(), &NotificationFilter, DEVICE_NOTIFY_WINDOW_HANDLE );
    if ( !hDevNotify )
    {
      //AfxMessageBox( CString( "Can't register device notification " ), MB_ICONEXCLAMATION );
      //return FALSE;
    }
  }

  return TRUE;
}

void CBackUpDlg::OnSelectChangeTab( NMHDR* pNMHDR, LRESULT* pResult )
{
  int l_intSelected = TabCtrl_GetCurSel( pNMHDR->hwndFrom );
  ChangeTab( l_intSelected );
  *pResult = 0;
}

void CBackUpDlg::ChangeTab( const int l_intSelected )
{
  activeJobsList.ShowWindow( l_intSelected == 2 ? SW_SHOW : SW_HIDE );
  switch ( l_intSelected )
  {
    case 0:
      EnableControl( TRUE, IDC_03_BUTTON_NEW );
      m_mfcListCtrlActions.ShowWindow( SW_HIDE );
      m_mfcListCtrlLog.ShowWindow( SW_HIDE );
      m_mfcListCtrlSchedules.ShowWindow( SW_SHOW );
      m_dwordSelectedListCtrl = 0;
      break;
    case 1:
      EnableControl( FALSE, IDC_03_BUTTON_NEW );
      m_mfcListCtrlLog.ShowWindow( SW_HIDE );
      m_mfcListCtrlSchedules.ShowWindow( SW_HIDE );
      m_mfcListCtrlActions.ShowWindow( SW_SHOW );
      m_dwordSelectedListCtrl = 1;
      break;
    case 2:
      EnableControl( FALSE, IDC_03_BUTTON_NEW );
      m_mfcListCtrlSchedules.ShowWindow( SW_HIDE );
      m_mfcListCtrlActions.ShowWindow( SW_HIDE );
      m_mfcListCtrlLog.ShowWindow( SW_HIDE );
      m_dwordSelectedListCtrl = 2;
      ChangeListSelection();
      RefreshActiveJobs();
      return;
    case 3:
      EnableControl( FALSE, IDC_03_BUTTON_NEW );
      m_mfcListCtrlSchedules.ShowWindow( SW_HIDE );
      m_mfcListCtrlActions.ShowWindow( SW_HIDE );
      m_mfcListCtrlLog.ShowWindow( SW_SHOW );
      m_dwordSelectedListCtrl = 3;
      int l_intCount = m_mfcListCtrlLog.GetItemCount();
      if ( l_intCount > 0 )
      {
        m_mfcListCtrlLog.EnsureVisible( l_intCount - 1, FALSE );
      }
      break;
  };

  ChangeListSelection();
  GetCurrentListCtrl()->CheckColumnsWidth();
  GetCurrentListCtrl()->Invalidate();         // to guarantee repaint
  GetCurrentListCtrl()->UpdateWindow();       // repaint now ( optional )
}

void CBackUpDlg::ResizeActiveJobsColumns()
{
  if ( !activeJobsList.GetSafeHwnd() || !activeJobsList.GetHeaderCtrl() ||
       activeJobsList.GetHeaderCtrl()->GetItemCount() != 3 )
  {
    return;
  }
  CRect client;
  activeJobsList.GetClientRect( &client );
  const int stopWidth = 28;
  const int textWidth = std::max( 0, client.Width() - stopWidth - GetSystemMetrics( SM_CXVSCROLL ) );
  activeJobsList.SetColumnWidth( 0, textWidth / 2 );
  activeJobsList.SetColumnWidth( 1, textWidth - textWidth / 2 );
  activeJobsList.SetColumnWidth( 2, stopWidth );
}

void CBackUpDlg::UpdateActiveJobsGrid()
{
  DWORD style = LVS_EX_FULLROWSELECT | LVS_EX_DOUBLEBUFFER;
  if ( Core()->GetInterfaceSet()->listCtrlGrid )
  {
    style |= LVS_EX_GRIDLINES;
  }
  activeJobsList.SetExtendedStyle( style );
}

void CBackUpDlg::RefreshActiveJobs()
{
  auto snapshot = Core()->GetRunner()->GetActiveJobs();
  if ( std::equal( snapshot.begin(), snapshot.end(), activeJobs.begin(), activeJobs.end(),
                   []( const auto& left, const auto& right )
                   {
                     return left.id == right.id && left.actionName == right.actionName &&
                            left.stopping == right.stopping;
                   } ))
  {
    return;
  }
  activeJobsList.SetRedraw( FALSE );
  for ( int row = activeJobsList.GetItemCount() - 1; row >= 0; --row )
  {
    const auto id = activeJobsList.GetItemData( row );
    if ( std::none_of( snapshot.begin(), snapshot.end(),
                      [id]( const auto& job ) { return job.id == id; } ))
    {
      activeJobsList.DeleteItem( row );
    }
  }
  for ( int row = 0; row < static_cast<int>( snapshot.size() ); ++row )
  {
    const auto& job = snapshot[row];
    if ( row == activeJobsList.GetItemCount() )
    {
      const int inserted = activeJobsList.InsertItem( row, job.scheduleName );
      if ( inserted < 0 )
      {
        snapshot.resize( row );
        break;
      }
      activeJobsList.SetItemData( inserted, job.id );
    }
    if ( activeJobsList.GetItemText( row, 1 ) != job.actionName )
    {
      activeJobsList.SetItemText( row, 1, job.actionName );
    }
  }
  activeJobs = std::move( snapshot );
  activeJobsList.SetRedraw( TRUE );
  activeJobsList.Invalidate( FALSE );
}

void CBackUpDlg::OnDrawActiveJob( NMHDR* header, LRESULT* result )
{
  auto* draw = reinterpret_cast<NMLVCUSTOMDRAW*>( header );
  *result = CDRF_DODEFAULT;
  switch ( draw->nmcd.dwDrawStage )
  {
    case CDDS_PREPAINT:
      *result = CDRF_NOTIFYITEMDRAW;
      break;
    case CDDS_ITEMPREPAINT:
      *result = CDRF_NOTIFYPOSTPAINT;
      break;
    case CDDS_ITEMPOSTPAINT:
    {
      const int row = static_cast<int>( draw->nmcd.dwItemSpec );
      CRect button;
      if ( row < static_cast<int>( activeJobs.size() ) &&
           activeJobsList.GetSubItemRect( row, 2, LVIR_BOUNDS, button ))
      {
        button.DeflateRect( 2, 0 );
        const bool stopping = activeJobs[row].stopping;
        ::DrawFrameControl( draw->nmcd.hdc, &button, DFC_BUTTON,
                          DFCS_BUTTONPUSH | ( stopping ? DFCS_INACTIVE : 0 ) );
        const int size = std::min( STOP_JOB_ICON_SIZE, button.Height() - 2 );
        if ( size > 0 )
        {
          const int x = button.CenterPoint().x - size / 2;
          const int y = button.CenterPoint().y - size / 2;
          if ( stopping )
          {
            ::DrawState( draw->nmcd.hdc, NULL, NULL, reinterpret_cast<LPARAM>( stopJobIcon ), 0,
                         x, y, size, size, DST_ICON | DSS_DISABLED );
          }
          else
          {
            ::DrawIconEx( draw->nmcd.hdc, x, y, stopJobIcon, size, size, 0, NULL, DI_NORMAL );
          }
        }
      }
      break;
    }
  }
}

void CBackUpDlg::StopActiveJob( int row )
{
  if ( row >= 0 && row < static_cast<int>( activeJobs.size() ) && !activeJobs[row].stopping )
  {
    Core()->GetRunner()->StopJob( activeJobsList.GetItemData( row ) );
    RefreshActiveJobs();
  }
}

void CBackUpDlg::OnClickActiveJob( NMHDR* header, LRESULT* result )
{
  const auto* click = reinterpret_cast<NMITEMACTIVATE*>( header );
  if ( click->iSubItem == 2 )
  {
    StopActiveJob( click->iItem );
  }
  *result = 0;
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
  if ( m_dwordSelectedListCtrl == 2 )
  {
    EnableControl( FALSE, IDC_03_BUTTON_EDIT );
    EnableControl( FALSE, IDC_03_BUTTON_DELETE );
    EnableControl( FALSE, IDC_03_BUTTON_RUNNOW );
    return;
  }
  if ( AbstractContainer::IsSelectedReadOnly( GetCurrentListCtrl()))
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

void CBackUpDlg::OnButtonNew()
{
  if ( m_mfcTabCtrl.GetCurSel() == 0 )
  {
    Core()->GetSchedules()->AddNew( TYPE_SCHEDULE, 0, GetCurrentListCtrl());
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
    case 3:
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
  int l_intDx, l_intDy;
  GetNewOffset( l_intDx, l_intDy );
  MoveSizeSize( IDC_03_TAB_MAIN, l_intDx, l_intDy );
  MoveSizeSize( IDC_03_LIST_SCHEDULES, l_intDx, l_intDy );
  MoveSizeSize( IDC_03_LIST_ACTIONS, l_intDx, l_intDy );
  MoveSizeSize( IDC_03_LIST_LOG, l_intDx, l_intDy );
  MoveSizeSize( IDC_03_LIST_ACTIVE_JOBS, l_intDx, l_intDy );
  ResizeActiveJobsColumns();
  MoveSizeTopWidth( IDC_03_STATIC_STATUS, l_intDy, l_intDx );
  MoveSizeLeft( IDC_03_STATIC_SEPARATOR, l_intDx );
  MoveSizeLeft( IDC_03_BUTTON_HELP, l_intDx );
  MoveSizeLeft( IDC_03_BUTTON_ABOUT, l_intDx );
  MoveSizeWidth( IDC_03_STATIC_TOOLBAR, l_intDx );
  MoveSizeWidth( IDC_03_STATIC_TOOLBAR2, l_intDx );
  InvalidateAllControls();
}

void CBackUpDlg::OnTimer( UINT_PTR nIDEvent )
{
  if ( m_boolAllowTimer )
  {
    m_boolAllowTimer = FALSE;

    EVENT_DATA data;
    data.type = TYPE_EVENT_TIME;
    // data.time contains current time
    BOOL changed = Core()->GetRunner()->HandleEvent( data ) > 0;
    if ( changed )
    {
      Core()->SaveSettings();
    }

    CString l_csTemp, l_csMessage;
    Core()->GetLanguage()->GetString( 0x00, 0x0E, &l_csTemp ); // Status bar info
    l_csMessage.Format( l_csTemp, Core()->GetSchedules()->GetEntriesCount(), Core()->GetActiveWorksCount());
    l_csMessage = _T( " " ) + l_csMessage;
    SetDlgItemText( IDC_03_STATIC_STATUS, l_csMessage );

    if ( Core()->GetInterfaceSet()->systemTrayIcon )
    {
      HWND l_hWndTray = ::FindWindow( _T( "Shell_TrayWnd" ), _T( "" ));
      if ( Core()->GetRunTimeSet()->m_hSystemTrayWnd != l_hWndTray )
      {
        m_boolTrayIconType = FALSE;
        systemTrayIcon = FALSE;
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
  LPSCHEDULE lp_ceSchedule = dynamic_cast< LPSCHEDULE >( AbstractContainer::GetEntryFromList( GetCurrentListCtrl()));
  if ( lp_ceSchedule != NULL )
  {
    CString l_csText, l_csMessage;
    Core()->GetLanguage()->GetString( 0x00, 0x0D, &l_csText );
    l_csMessage.Format( l_csText, lp_ceSchedule->GetAlias());
    Core()->GetMessages()->AddMessage( l_csMessage, MICON_WARNING );
    Core()->GetRunner()->RunNow( lp_ceSchedule );
    Core()->SaveSettings();
  }
}

void CBackUpDlg::OnScheduleRemoving( Schedule* schedulePtr )
{
  m_mfcListCtrlSchedules.CtrlDeleteItem( schedulePtr );
}

void CBackUpDlg::ShowUserMessage( LPCWSTR text )
{
  std::lock_guard<std::mutex> lock( jobHostMutex );
  pendingUserMessages.emplace_back( text );
  if ( !PostMessage( MSG_JOB_HOST_REQUEST ) )
  {
    pendingUserMessages.pop_back();
    Core()->GetMessages()->AddMessage( text, MICON_INFO );
  }
}

void CBackUpDlg::OnJobsChanged()
{
  PostMessage( MSG_ACTIVE_JOBS_CHANGED );
}

LRESULT CBackUpDlg::OnActiveJobsChanged( WPARAM, LPARAM )
{
  if ( Core()->GetRunner()->CollectFinishedJobs() )
  {
    Core()->SaveSettings();
  }
  if ( m_dwordSelectedListCtrl == 2 )
  {
    RefreshActiveJobs();
  }
  return 0;
}

std::future<void> CBackUpDlg::SaveBeforePowerAction()
{
  std::lock_guard<std::mutex> lock( jobHostMutex );
  pendingPowerSaves.emplace_back();
  auto saved = pendingPowerSaves.back().get_future();
  if ( !PostMessage( MSG_JOB_HOST_REQUEST ) )
  {
    pendingPowerSaves.pop_back();
  }
  return saved;
}

LRESULT CBackUpDlg::OnJobHostRequest( WPARAM, LPARAM )
{
  std::deque<std::promise<void>> saves;
  {
    std::lock_guard<std::mutex> lock( jobHostMutex );
    saves.swap( pendingPowerSaves );
  }
  if ( !saves.empty() )
  {
    Core()->SaveSettings();
    for ( auto& saved : saves )
    {
      saved.set_value();
    }
  }

  if ( showingJobMessage )
  {
    return 0;
  }
  showingJobMessage = true;
  for ( ;; )
  {
    CString text;
    {
      std::lock_guard<std::mutex> lock( jobHostMutex );
      if ( pendingUserMessages.empty() )
      {
        break;
      }
      text = std::move( pendingUserMessages.front() );
      pendingUserMessages.pop_front();
    }
    WndShow();
    AfxMessageBox( text );
  }
  showingJobMessage = false;
  return 0;
}

void CBackUpDlg::OnButtonSetting()
{
  CESettingsDlg l_mfcSettingsDlg;
  BOOL l_boolTray = Core()->GetInterfaceSet()->systemTrayIcon;
  if ( l_mfcSettingsDlg.DoModal() == IDOK )
  {
    UpdateActiveJobsGrid();
    if ( l_boolTray != Core()->GetInterfaceSet()->systemTrayIcon )
    {
      if ( Core()->GetInterfaceSet()->systemTrayIcon )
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
  ShellExecute( GetDesktopWindow()->m_hWnd, _T( "open" ), _T( "HH.EXE" ), _T( "ms-its:backuptime.chm::/html/main-window.html" ), NULL, SW_SHOWDEFAULT );
}

BOOL CBackUpDlg::PreTranslateMessage( MSG* pMsg )
{
  if ( pMsg->message == WM_KEYDOWN )
  {
    if ( pMsg->hwnd == activeJobsList.GetSafeHwnd() &&
         ( pMsg->wParam == VK_SPACE || pMsg->wParam == VK_RETURN ))
    {
      StopActiveJob( activeJobsList.GetNextItem( -1, LVNI_SELECTED ) );
      return TRUE;
    }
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

LRESULT CBackUpDlg::OnDeviceChange( WPARAM wParam, LPARAM lParam )
{
  EVENT_DATA data;
  data.type = TYPE_EVENT_DEVICE;
  data.message = ( UINT )wParam;
  CString templateString, messageString;
  // split messages that contains more than one volume info into separate messages
  DEV_BROADCAST_HDR* deviceHdrPtr = ( DEV_BROADCAST_HDR* )lParam;
  if ( wParam == DBT_DEVICEARRIVAL || wParam == DBT_DEVICEREMOVECOMPLETE )
  {
    // exact device detection
    if ( deviceHdrPtr->dbch_devicetype == DBT_DEVTYP_VOLUME )
    {
      DEV_BROADCAST_VOLUME* volumePtr = ( DEV_BROADCAST_VOLUME* )lParam;
      if ( volumePtr->dbcv_unitmask != 0 )
      {
        // GetVolumeInformation
        wchar_t volumeNameBuffer[ _MAX_PATH ];
        DWORD volumeSerialNumber;
        DWORD maximumComponentLength;
        DWORD fileSystemFlags;
        // GetVolumeInformation

        DWORD drives = volumePtr->dbcv_unitmask;
        wchar_t driveLetter = L'A';
        while ( drives > 0 )
        {
          if ( drives & 0x01 )
          {
            data.messageData = driveLetter;
            data.messageData += L":\\";

            // check drive in driveLetter
            // get volume name because we should match the mask
            if ( GetVolumeInformation( data.messageData.c_str(), volumeNameBuffer, _MAX_PATH, &volumeSerialNumber, &maximumComponentLength, &fileSystemFlags, NULL, 0 ) )
            {
              data.messageDataName = volumeNameBuffer;

              if ( wParam == DBT_DEVICEARRIVAL )
              {
                // connected
                Core()->GetLanguage()->GetString( 0, 0x21, &templateString );
              }
              else
              {
                // disconnected
                Core()->GetLanguage()->GetString( 0, 0x22, &templateString );
              }
              messageString.Format( templateString, data.messageDataName.c_str(), data.messageData.c_str());
              Core()->GetMessages()->AddMessage( messageString, MICON_DEVICE );

              // check events
              if ( Core()->GetRunner()->HandleEvent( data ) > 0 )
              {
                Core()->SaveSettings();
              }
            }
          }
          ++driveLetter;
          drives >>= 1;
        }
      }
    }
  }
  return 0;
}

void CBackUpDlg::OnOK()
{}

void CBackUpDlg::OnCancel()
{
  if (( !Core()->GetInterfaceSet()->askBeforeExit ) || ( Core()->GetLanguage()->Question( BYTE( 0x00 ))))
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
  Core()->GetRunner()->SetHost( NULL );
  Core()->GetRunner()->StopAndJoinJobs();

  if ( Core()->GetInterfaceSet()->systemTrayIcon )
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
  LPENTRY entryPtr = AbstractContainer::GetEntryFromList( GetCurrentListCtrl());
  CMenu l_mfcMenu;
  l_mfcMenu.CreatePopupMenu();
  POINT l_stPoint;
  RECT l_stRect;
  GetCursorPos( &l_stPoint );
  int selected_item;
  if ( entryPtr != NULL )
  {
    l_stPoint.y = 0;
    GetCurrentListCtrl()->GetWindowRect( &l_stRect );
    l_stPoint.y = l_stRect.top;
    GetCurrentListCtrl()->GetSelectedItem(selected_item);
    GetCurrentListCtrl()->GetItemRect(selected_item, &l_stRect, LVIR_LABEL);
    l_stPoint.y += l_stRect.bottom + 1;
  }
  selected_item = m_mfcTabCtrl.GetCurSel();

  switch (selected_item)
  {
    case 0:
    {
      if ( Core()->GetLanguage()->GetMenu( 0xF1, &l_mfcMenu ))
      {
        CString l_csText;
        if ( entryPtr == NULL )
        {
          l_mfcMenu.EnableMenuItem( 2, MF_GRAYED );
          l_mfcMenu.EnableMenuItem( 3, MF_GRAYED );
          l_mfcMenu.EnableMenuItem( 5, MF_GRAYED );
          l_mfcMenu.EnableMenuItem( 8, MF_GRAYED );
        }
        SetForegroundWindow();
        int menu_selected = TrackPopupMenuEx( l_mfcMenu.GetSafeHmenu(), TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD, l_stPoint.x, l_stPoint.y, GetSafeHwnd(), NULL );
        if (menu_selected)
        {
          switch (menu_selected)
          {
            case 1:
              OnButtonNew();
              break;
            case 2:
              Core()->GetSchedules()->AddNewCopy( entryPtr, GetCurrentListCtrl());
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
                Core()->GetRunner()->RunNow( lp_ceSchedule );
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

  *pResult = 0;
}
