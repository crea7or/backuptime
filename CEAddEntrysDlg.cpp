// Document modified at : Sunday, May 16, 2010 4:08:46 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEAddEntrysDlg.cpp : implementation file
#include "stdafx.h"
#include "CEAddEntrysDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define THIS_WND	0x08

DWORD gControls008[] =
{
  0x0800, IDC_08_STATIC_HEADTEXT,
  0x0200, IDOK,
  0x0201, IDCANCEL,
  0x0208, IDC_08_BUTTON_NEW_ENTRY,
  0
};

DWORD gToolTips008[] =
{
  0xA000, IDC_08_BUTTON_HELP,
  0xA800,	IDC_08_LIST_SOURCE_ENTRYS,
  0
};

CEAddEntrysDlg::CEAddEntrysDlg( LPABSTRACTCONTAINER lp_ceSource, LPABSTRACTCONTAINER lp_ceDestination, CWnd* pParent /*=NULL*/ ) : CEResizeDialog( CEAddEntrysDlg::IDD, pParent )
{
  SetWindowSettingsStructure( &Core()->GetWindowsSet()->m_stAddEntrys );
  //{{AFX_DATA_INIT(CEAddEntrysDlg)
  //}}AFX_DATA_INIT

  mp_ceAddedAction = NULL;
  m_intAdded = 0;
  m_intDublicated = 0;
  mp_ceSource = lp_ceSource;
  mp_ceDestination = lp_ceDestination;
  mp_dwordToolTips = gToolTips008;
}

void CEAddEntrysDlg::DoDataExchange( CDataExchange* pDX )
{
  CEResizeDialog::DoDataExchange( pDX );
  //{{AFX_DATA_MAP(CEAddEntrysDlg)
  DDX_Control( pDX, IDC_08_BUTTON_HELP, m_ctrlButtonHelp08 );
  DDX_Control( pDX, IDC_08_LIST_SOURCE_ENTRYS, m_mfcListCtrl );
  //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP( CEAddEntrysDlg, CEResizeDialog )
  //{{AFX_MSG_MAP(CEAddEntrysDlg)
  ON_BN_CLICKED( IDC_08_BUTTON_NEW_ENTRY, NewEntry )
  ON_NOTIFY( NM_DBLCLK, IDC_08_LIST_SOURCE_ENTRYS, OnDblClickList )
  ON_BN_CLICKED( IDC_08_BUTTON_HELP, OnButtonHelp )
  //}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL CEAddEntrysDlg::OnInitDialog()
{
  CEResizeDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow( this, gControls008 );

  mp_ceSource->AddListCtrlColumns( &m_mfcListCtrl, TRUE );
  mp_ceSource->AddItemsToListCtrl( &m_mfcListCtrl );

  GetDlgItem( IDC_08_BUTTON_NEW_ENTRY )->EnableWindow( mp_ceSource->GetUserAccess());

  m_ctrlButtonHelp08.SetIcon( IDI_ICON_HELP_SMALL );

  return TRUE;
}

void CEAddEntrysDlg::OnOK()
{
  int l_intItem;
  POSITION l_stPos = m_mfcListCtrl.GetFirstSelectedItemPosition();
  if ( l_stPos != NULL )
  {
    while ( l_stPos )
    {
      l_intItem = m_mfcListCtrl.GetNextSelectedItem( l_stPos );
      CopyItem( l_intItem );
    }
    CEResizeDialog::OnOK();
  }
  else
  {
    Core()->GetLanguage()->Warning( 0x05 );
  }
}

BOOL CEAddEntrysDlg::CopyItem( int l_intItem )
{
  BOOL l_boolResult = FALSE;
  CString l_csTemp, l_csMsg;
  LPENTRY lp_ceEntry;
  lp_ceEntry = reinterpret_cast< LPENTRY >( m_mfcListCtrl.GetItemData( l_intItem ));
  mp_ceAddedAction = lp_ceEntry->GetNewCopy();
  mp_ceDestination->AddEntry( mp_ceAddedAction );
  m_intAdded++;
  l_boolResult = TRUE;
  return l_boolResult;
}

void CEAddEntrysDlg::ReCalculateLayout()
{
  int l_intDx, l_intDy;
  GetNewOffset( l_intDx, l_intDy );

  MoveSizeSize( IDC_08_LIST_SOURCE_ENTRYS, l_intDx, l_intDy );
  MoveSizeTopWidth( IDC_08_STATIC_SEPARATOR, l_intDy, l_intDx );
  MoveSizeLeft( IDC_08_BUTTON_HELP, l_intDx );
  MoveSizeTop( IDC_08_BUTTON_NEW_ENTRY, l_intDy );
  MoveSizePos( IDOK, l_intDx, l_intDy );
  MoveSizePos( IDCANCEL, l_intDx, l_intDy );

  InvalidateAllControls();
}

void CEAddEntrysDlg::NewEntry()
{
  //	mp_ceSource->AddNewEntry();
  //	mp_ceSource->AddItemsToListCtrl( &m_mfcListCtrl , TRUE );
}

void CEAddEntrysDlg::OnDblClickList( NMHDR* /*pNMHDR*/, LRESULT* pResult )
{
  OnOK();
  *pResult = 0;
}


void CEAddEntrysDlg::OnButtonHelp()
{
  ShellExecute( GetDesktopWindow()->m_hWnd, _T( "open" ), _T( "HH.EXE" ), _T( "ms-its:backuptime.chm::/html/add-entrys.html" ), NULL, SW_SHOWDEFAULT );
}
