// Document modified at : Sunday, May 16, 2010 4:18:10 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEScheduleDlg.cpp : implementation file
#include "stdafx.h"
#include "CEScheduleDlg.h"
#include "CEAddEntrysDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define THIS_WND	0x07

DWORD gControls007[] =
{
  0x0700, IDC_07_STATIC_00,
  0x0200, IDOK,
  0x0201, IDCANCEL,
  0x0202, IDC_07_STATIC_02,
  0x0203, IDC_07_STATIC_03,
  0x0204, IDC_07_BUTTON_ACTION_ADD,
  0x0205, IDC_07_BUTTON_ACTION_DELETE,
  0x0206, IDC_07_BUTTON_ACTION_SETUP,
  0x0207, IDC_07_BUTTON_ACTION_MOVE,
  0x0204, IDC_07_BUTTON_TASK_ADD,
  0x0205, IDC_07_BUTTON_TASK_DELETE,
  0x0206, IDC_07_BUTTON_TASK_SETUP,
  0x0701, IDC_07_STATIC_01,
  0x0702, IDC_07_CHECK_ACTIVE,
  0x0703, IDC_07_CHECK_DELETE_AFTER,
  0
};

DWORD gToolTips007[] =
{
  0xA000, IDC_07_BUTTON_HELP,
  0xA700,	IDC_07_BUTTON_ACTION_ADD,
  0xA701,	IDC_07_BUTTON_ACTION_DELETE,
  0xA702, IDC_07_BUTTON_ACTION_SETUP,
  0xA703, IDC_07_BUTTON_ACTION_MOVE,
  0xA704, IDC_07_BUTTON_TASK_ADD,
  0xA705, IDC_07_BUTTON_TASK_DELETE,
  0xA706, IDC_07_BUTTON_TASK_SETUP,
  0xA707, IDC_07_CHECK_ACTIVE,
  0xA708, IDC_07_CHECK_DELETE_AFTER,
  0
};


CEScheduleDlg::CEScheduleDlg( LPSCHEDULE lp_ceSchedule, CWnd* pParent /*=NULL*/ ) : CEResizeDialog( CEScheduleDlg::IDD, pParent )
{
  SetWindowSettingsStructure( &Core()->GetWindowsSet()->m_stSchedulerEditor );

  mp_dwordToolTips = gToolTips007;
  //{{AFX_DATA_INIT( CEScheduleDlg )
  m_boolDeleteAfterEvent = FALSE;
  //}}AFX_DATA_INIT
  mp_ceSchedule = lp_ceSchedule;
  m_csAlias = mp_ceSchedule->GetAlias();
  m_csOldAlias = m_csAlias;
  if ( m_csAlias.IsEmpty())
  {
    Core()->GetLanguage()->GetString( 0x00, 0x26, &m_csAlias );
  }
  m_csDescription = mp_ceSchedule->GetDescription();
  m_boolActive = mp_ceSchedule->IsActive();
  m_boolDeleteAfterEvent = mp_ceSchedule->IsDeleteAfterEvent();
}

void CEScheduleDlg::DoDataExchange( CDataExchange* pDX )
{
  CEResizeDialog::DoDataExchange( pDX );
  //{{AFX_DATA_MAP( CEScheduleDlg )
  DDX_Control( pDX, IDC_07_BUTTON_HELP, m_ctrlButtonHelp07 );
  DDX_Control( pDX, IDC_07_LIST_TASKS, m_ctrlListEvents );
  DDX_Control( pDX, IDC_07_LIST_ACTIONS, m_ctrlListActions );
  DDX_Text( pDX, IDC_EDIT_ALIAS, m_csAlias );
  DDV_MaxChars( pDX, m_csAlias, 32 );
  DDX_Text( pDX, IDC_EDIT_DESCRIPTION, m_csDescription );
  DDV_MaxChars( pDX, m_csDescription, 256 );
  DDX_Check( pDX, IDC_07_CHECK_ACTIVE, m_boolActive );
  DDX_Check( pDX, IDC_07_CHECK_DELETE_AFTER, m_boolDeleteAfterEvent );
  //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP( CEScheduleDlg, CEResizeDialog )
  //{{AFX_MSG_MAP( CEScheduleDlg )
  ON_BN_CLICKED( IDC_07_BUTTON_ACTION_ADD, ActionAdd )
  ON_BN_CLICKED( IDC_07_BUTTON_TASK_ADD, TaskAdd )
  ON_BN_CLICKED( IDC_07_BUTTON_ACTION_DELETE, ActionDelete )
  ON_BN_CLICKED( IDC_07_BUTTON_ACTION_SETUP, ActionSetup )
  ON_BN_CLICKED( IDC_07_BUTTON_ACTION_MOVE, ActionMove )
  ON_BN_CLICKED( IDC_07_BUTTON_TASK_DELETE, TaskDelete )
  ON_NOTIFY( NM_DBLCLK, IDC_07_LIST_ACTIONS, DblClickListActions )
  ON_NOTIFY( NM_DBLCLK, IDC_07_LIST_TASKS, DblClickListEvents )
  ON_BN_CLICKED( IDC_07_BUTTON_TASK_SETUP, TaskSetup )
  ON_BN_CLICKED( IDC_07_BUTTON_HELP, OnButtonHelp )
  ON_BN_CLICKED( IDC_07_CHECK_ACTIVE, OnCheckActive )
  ON_NOTIFY( LVN_ITEMCHANGED, IDC_07_LIST_ACTIONS, OnItemChangedActions )
  ON_NOTIFY( LVN_ITEMCHANGED, IDC_07_LIST_TASKS, OnItemChangedTasks )
  ON_NOTIFY( NM_RCLICK, IDC_07_LIST_ACTIONS, OnRclickListActions )
  //}}AFX_MSG_MAP
END_MESSAGE_MAP()


BOOL CEScheduleDlg::OnInitDialog()
{
  CEResizeDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow( this, gControls007 );

  mp_ceSchedule->GetEvents()->AddListCtrlColumns( &m_ctrlListEvents, TRUE );
  mp_ceSchedule->GetEvents()->AddItemsToListCtrl( &m_ctrlListEvents );
  mp_ceSchedule->GetActions()->AddListCtrlColumns( &m_ctrlListActions, TRUE );
  mp_ceSchedule->GetActions()->AddItemsToListCtrl( &m_ctrlListActions );

  ChangeTasksSelection();
  ChangeActionsSelection();

  m_ctrlButtonHelp07.SetIcon( IDI_ICON_HELP_SMALL );

  return TRUE;
}

void CEScheduleDlg::OnOK()
{
  UpdateData();
  int l_intIndex, l_intCompare;
  if ( !m_csAlias.IsEmpty())
  {
    l_intIndex = Core()->GetSchedules()->SearchBy( m_csAlias );
    l_intCompare = m_csAlias.CompareNoCase( m_csOldAlias );
    if ( !( l_intIndex != -1 && l_intCompare != 0 ))
    {
      mp_ceSchedule->SetAlias( m_csAlias );
      mp_ceSchedule->SetDescription( m_csDescription );
      mp_ceSchedule->SetActive( m_boolActive );
      mp_ceSchedule->SetDeleteAfterEvent( m_boolDeleteAfterEvent );
      CEResizeDialog::OnOK();
    }
    else
    {
      Core()->GetLanguage()->Warning( BYTE( 0x04 ));
    }
  }
  else
  {
    Core()->GetLanguage()->Warning( BYTE( 0x03 ));
  }
}

void CEScheduleDlg::OnCancel()
{
  CEResizeDialog::OnCancel();
}

void CEScheduleDlg::ActionAdd()
{
  CEAddEntrysDlg l_mfcDialog( Core()->GetActions(), mp_ceSchedule->GetActions());
  if ( l_mfcDialog.DoModal() == IDOK )
  {
    mp_ceSchedule->GetActions()->AddItemsToListCtrl( &m_ctrlListActions, TRUE );
    if ( l_mfcDialog.GetAddedAction() != NULL )
    {
      l_mfcDialog.GetAddedAction()->Edit();
    }
  }
}

void CEScheduleDlg::TaskAdd()
{
  mp_ceSchedule->GetEvents()->AddNew( TYPE_EVENT_TIME, 0, &m_ctrlListEvents );
}

void CEScheduleDlg::ActionDelete()
{
  mp_ceSchedule->GetActions()->DeleteEntryPlus( &m_ctrlListActions );
}

void CEScheduleDlg::ActionSetup()
{
  mp_ceSchedule->GetActions()->EditEntry( &m_ctrlListActions );
}

void CEScheduleDlg::ActionMove()
{
  mp_ceSchedule->GetActions()->MoveUpAction( &m_ctrlListActions );
}

void CEScheduleDlg::TaskDelete()
{
  mp_ceSchedule->GetEvents()->DeleteEntryPlus( &m_ctrlListEvents );
}

void CEScheduleDlg::DblClickListActions( NMHDR* /*pNMHDR*/, LRESULT* pResult )
{
  ActionSetup();
  *pResult = 0;
}

void CEScheduleDlg::DblClickListEvents( NMHDR* /*pNMHDR*/, LRESULT* pResult )
{
  TaskSetup();
  *pResult = 0;
}

void CEScheduleDlg::TaskSetup()
{
  mp_ceSchedule->GetEvents()->EditEntry( &m_ctrlListEvents );
}

void CEScheduleDlg::OnButtonHelp()
{
  ShellExecute( GetDesktopWindow()->m_hWnd, _T( "open" ), _T( "HH.EXE" ), _T( "ms-its:backuptime.chm::/html/schedule-editor.html" ), NULL, SW_SHOWDEFAULT );
}

void CEScheduleDlg::OnCheckActive()
{
  UpdateData();
  mp_ceSchedule->SetActive( m_boolActive );
}

void CEScheduleDlg::OnItemChangedActions( NMHDR* /*pNMHDR*/, LRESULT* pResult )
{
  ChangeActionsSelection();
  *pResult = 0;
}

void CEScheduleDlg::OnItemChangedTasks( NMHDR* /*pNMHDR*/, LRESULT* pResult )
{
  ChangeTasksSelection();
  *pResult = 0;
}

void CEScheduleDlg::ChangeActionsSelection()
{
  BOOL l_boolEnable = FALSE;
  LPENTRY lp_ceEntry = mp_ceSchedule->GetActions()->GetEntryFromList( &m_ctrlListActions );
  if ( lp_ceEntry != NULL )
  {
    l_boolEnable = TRUE;
  }
  EnableControl( l_boolEnable, IDC_07_BUTTON_ACTION_DELETE );
  EnableControl( l_boolEnable, IDC_07_BUTTON_ACTION_SETUP );
  EnableControl( l_boolEnable, IDC_07_BUTTON_ACTION_MOVE );
}

void CEScheduleDlg::ChangeTasksSelection()
{
  BOOL l_boolEnable = FALSE;
  LPENTRY lp_ceEntry = mp_ceSchedule->GetEvents()->GetEntryFromList( &m_ctrlListEvents );
  if ( lp_ceEntry != NULL )
  {
    l_boolEnable = TRUE;
  }
  EnableControl( l_boolEnable, IDC_07_BUTTON_TASK_DELETE );
  EnableControl( l_boolEnable, IDC_07_BUTTON_TASK_SETUP );
}

void CEScheduleDlg::OnRclickListActions( NMHDR* /*pNMHDR*/, LRESULT* pResult )
{
  LPENTRY lp_ceEntry = CEAbstractContainer::GetEntryFromList( &m_ctrlListActions );
  CMenu l_mfcMenu;
  l_mfcMenu.CreatePopupMenu();
  POINT l_stPoint;
  RECT l_stRect;
  GetCursorPos( &l_stPoint );
  if ( lp_ceEntry != NULL )
  {
    l_stPoint.y = 0;
    m_ctrlListActions.GetWindowRect( &l_stRect );
    l_stPoint.y = l_stRect.top;
    m_ctrlListActions.GetItemRect( lp_ceEntry->GetListItem(), &l_stRect, LVIR_LABEL );
    l_stPoint.y += l_stRect.bottom + 1;
  }

  if ( Core()->GetLanguage()->GetMenu( 0xF2, &l_mfcMenu ))
  {
    CString l_csText;
    if ( lp_ceEntry == NULL )
    {
      l_mfcMenu.EnableMenuItem( 2, MF_GRAYED );
      l_mfcMenu.EnableMenuItem( 3, MF_GRAYED );
      l_mfcMenu.EnableMenuItem( 5, MF_GRAYED );
      l_mfcMenu.EnableMenuItem( 7, MF_GRAYED );
    }
    SetForegroundWindow();
    int l_intSelected = TrackPopupMenuEx( l_mfcMenu.GetSafeHmenu(), TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD, l_stPoint.x, l_stPoint.y, GetSafeHwnd(), NULL );
    if ( l_intSelected )
    {
      switch ( l_intSelected )
      {
        case 1:
          ActionAdd();
          break;
        case 2:
          mp_ceSchedule->GetActions()->AddNewCopy( lp_ceEntry, &m_ctrlListActions );
          break;
        case 3:
          ActionSetup();
          break;
        case 5:
          ActionMove();
          break;
        case 7:
          ActionDelete();
          break;
      }
    }
  }
  /*
  ;
  ;Actions menu
  ;
  F2,01. Add Action
  F2,02. Add copy of Action
  F2,03. Setup Action
  F2,04. %
  F2,05. Move action up
  F2,06. %
  F2,07. Delete Action
  */

  *pResult = 0;
}


void  CEScheduleDlg::ReCalculateLayout()
{
  int l_intDx, l_intDy;
  GetNewOffset( l_intDx, l_intDy );

  MoveSizeLeft( IDC_07_BUTTON_HELP, l_intDx );
  MoveSizeSize( IDC_07_LIST_ACTIONS, l_intDx, l_intDy );
  MoveSizeTopWidth( IDC_07_STATIC_01, l_intDy, l_intDx );
  MoveSizeTopWidth( IDC_07_LIST_TASKS, l_intDy, l_intDx );
  MoveSizeTop( IDC_07_BUTTON_TASK_ADD, l_intDy );
  MoveSizeTop( IDC_07_BUTTON_TASK_DELETE, l_intDy );
  MoveSizeTop( IDC_07_BUTTON_TASK_SETUP, l_intDy );
  MoveSizeTop( IDC_07_CHECK_ACTIVE, l_intDy );
  MoveSizeTop( IDC_07_CHECK_DELETE_AFTER, l_intDy );
  MoveSizeTopWidth( IDC_07_STATIC_SEPARATOR1, l_intDy, l_intDx );
  MoveSizeTopWidth( IDC_07_STATIC_SEPARATOR2, l_intDy, l_intDx );

  MoveSizeTop( IDC_07_STATIC_02, l_intDy );
  MoveSizeTop( IDC_07_STATIC_03, l_intDy );
  MoveSizeTopWidth( IDC_EDIT_ALIAS, l_intDy, l_intDx );
  MoveSizeTopWidth( IDC_EDIT_DESCRIPTION, l_intDy, l_intDx );
  MoveSizePos( IDOK, l_intDx, l_intDy );
  MoveSizePos( IDCANCEL, l_intDx, l_intDy );

  InvalidateAllControls();
}
