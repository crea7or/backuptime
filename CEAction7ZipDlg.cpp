// Document modified at : Monday, May 10, 2010 4:29:41 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEAction7ZipDlg.cpp : implementation file
#include "stdafx.h"
#include "CEAction7ZipDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define THIS_WND	0x16

DWORD gControls016[]=
{ 
	0x1600, IDC_16_STATIC_00,
	0x0200, IDOK,
	0x0201, IDCANCEL,
	0x0202, IDC_16_STATIC_02,
	0x0203, IDC_16_STATIC_03,
	0x0204, IDC_16_BUTTON_SOURCE_ADD,
	0x0205, IDC_16_BUTTON_SOURCE_DELETE,
	0x0206, IDC_16_BUTTON_SOURCE_EDIT,
	0x0204, IDC_16_BUTTON_DESTINATION_ADD,
	0x0205, IDC_16_BUTTON_DESTINATION_DELETE,
	0x0209, IDC_16_BUTTON_DESTINATION_ADD_DYNAMIC,
	0x0206, IDC_16_BUTTON_DESTINATION_EDIT,
	0x020D, IDC_16_BUTTON_SOURCE_CUSTOM,
	0x1601, IDC_16_STATIC_01,
	0x1602, IDC_16_STATIC_ZIP_NAME,
	0x1603, IDC_16_STATIC_ZIP_PREVIEW_TXT,
	0x1604, IDC_16_CHECK_ONLY_NEW_MODIFIED,
	0x1605, IDC_16_STATIC_04,
//	0x1606, IDC_16_CHECK_KEEP_ONLY_LAST,
//	0x1607, IDC_16_STATIC_05,
	0
};

DWORD gToolTips016[]=
{ 
	0xA000, IDC_16_BUTTON_HELP,
	0xB000,	IDC_16_BUTTON_SOURCE_ADD,
	0xB001,	IDC_16_BUTTON_SOURCE_EDIT,
	0xB002, IDC_16_BUTTON_SOURCE_DELETE,
	0xB000, IDC_16_BUTTON_DESTINATION_ADD,
	0xB003, IDC_16_BUTTON_DESTINATION_ADD_DYNAMIC,
	0xB001, IDC_16_BUTTON_DESTINATION_EDIT,
	0xB002, IDC_16_BUTTON_DESTINATION_DELETE,
	0
};

CEAction7ZipDlg::CEAction7ZipDlg( LPACTION7ZIP lp_ceAction, CWnd* pParent /*=NULL*/) : CEActionDialog( CLEAN_USE, lp_ceAction , CEAction7ZipDlg::IDD, pParent)
{
	SetWindowSettingsStructure( &Core()->GetWindowsSet()->m_stAction7ZipEditor );
	mp_dwordToolTips = gToolTips016;
	//{{AFX_DATA_INIT(CEAction7ZipDlg)
	//}}AFX_DATA_INIT
	mp_ceAction = lp_ceAction;

	m_boolOnlyNewModified = mp_ceAction->GetOptionOnlyNewAndModified();
	m_dwordFullEveryValue = mp_ceAction->GetOptionCopyFullSourceEveryValue();

}

void CEAction7ZipDlg::DoDataExchange(CDataExchange* pDX)
{
	CEActionDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CEAction7ZipDlg)
	DDX_Control(pDX, IDC_16_CHECK_ONLY_NEW_MODIFIED, m_ctrlOnlyNewButton);
	DDX_Control(pDX, IDC_16_COMBO_FULL_TYPE, m_ctrlComboBoxFullType);
	DDX_Check(pDX, IDC_16_CHECK_ONLY_NEW_MODIFIED, m_boolOnlyNewModified);
	DDX_Text(pDX, IDC_16_EDIT_FULL_VALUE, m_dwordFullEveryValue);
	DDV_MinMaxDWord(pDX, m_dwordFullEveryValue, 0, 1048576);
	DDX_Control(pDX, IDC_16_BUTTON_HELP, m_ctrlButtonHelp16);
	DDX_Control(pDX, IDC_16_LIST_SOURCE, m_ctrlListSource);
	DDX_Control(pDX, IDC_16_LIST_DESTINATION, m_ctrlListDestination);
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CEAction7ZipDlg, CEActionDialog)
	//{{AFX_MSG_MAP(CEAction7ZipDlg)
	ON_BN_CLICKED(IDC_16_BUTTON_DESTINATION_ADD, DestinationAdd)
	ON_BN_CLICKED(IDC_16_BUTTON_SOURCE_ADD, SourceAdd)
	ON_BN_CLICKED(IDC_16_BUTTON_SOURCE_EDIT, SourceFolderEdit)
	ON_NOTIFY(NM_DBLCLK, IDC_16_LIST_SOURCE, DblClickListSource)
	ON_NOTIFY(NM_DBLCLK, IDC_16_LIST_DESTINATION, DblClickListDestination)
	ON_BN_CLICKED(IDC_16_BUTTON_SOURCE_DELETE, SourceDelete)
	ON_BN_CLICKED(IDC_16_BUTTON_DESTINATION_DELETE, DestinationDelete)
	ON_BN_CLICKED(IDC_16_BUTTON_HELP, OnButtonHelp)
	ON_BN_CLICKED(IDC_16_BUTTON_DESTINATION_ADD_DYNAMIC, DestinationAddDynamic)
	ON_BN_CLICKED(IDC_16_BUTTON_DESTINATION_EDIT, DestinationEdit)
	ON_EN_CHANGE(IDC_EDIT_INFO, OnChangeZipName)
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_16_LIST_DESTINATION, OnChangeDestination)
	ON_NOTIFY(LVN_ITEMCHANGED, IDC_16_LIST_SOURCE, OnChangeSource)
	ON_BN_CLICKED(IDC_16_BUTTON_SOURCE_CUSTOM, OnButtonSourceCustom)
	ON_NOTIFY(NM_RCLICK, IDC_16_LIST_SOURCE, OnRclickListSource)
	ON_NOTIFY(NM_RCLICK, IDC_16_LIST_DESTINATION, OnRclickListDestination)
	ON_BN_CLICKED(IDC_16_CHECK_ONLY_NEW_MODIFIED, OnCheckOnlyNewModified)
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()


BOOL CEAction7ZipDlg::OnInitDialog() 
{
	CEActionDialog::OnInitDialog();

	Core()->GetLanguage()->OnInitWindow( this, gControls016 );

	mp_ceAction->GetSourceFolders()->AddListCtrlColumns( &m_ctrlListSource , TRUE );
	mp_ceAction->GetSourceFolders()->AddItemsToListCtrl( &m_ctrlListSource );

	mp_ceAction->GetDestinationFolders()->AddListCtrlColumns( &m_ctrlListDestination , TRUE );
	mp_ceAction->GetDestinationFolders()->AddItemsToListCtrl( &m_ctrlListDestination );

	m_ctrlButtonHelp16.SetIcon( IDI_ICON_HELP_SMALL );

	Core()->GetLanguage()->GetCombobox( 0x89,  &m_ctrlComboBoxFullType );
	
	// dependent checks
	//	m_ctrlCopyEvenIfUnchanged.AddControlToList( IDC_10_CHECK_ONLY_NEW_MODIFIED );
	
	m_ctrlOnlyNewButton.AddControlToList( IDC_16_EDIT_FULL_VALUE );
	m_ctrlOnlyNewButton.AddControlToList( IDC_16_COMBO_FULL_TYPE );
	m_ctrlOnlyNewButton.AddControlToList( IDC_16_STATIC_04 );
	m_ctrlOnlyNewButton.SetCheck( m_boolOnlyNewModified ? 1 : 0  );
	
	m_ctrlComboBoxFullType.SetCurSel( mp_ceAction->GetOptionCopyFullSourceEveryType());


	ChangeDestinationSelection();
	ChangeSourceSelection();
	ShowPreview();

	return TRUE;
}

void CEAction7ZipDlg::ShowPreview()
{
	UpdateData();
	CTime l_mfcTime;
	l_mfcTime = CTime::GetCurrentTime();
	CString l_csPreview = _T(" "), l_csConfiguration;
	l_csConfiguration = l_mfcTime.Format( m_csInfo );
	CEFile::ReplaceBadSymbols( &l_csConfiguration );
	l_csPreview += l_csConfiguration;
	SetDlgItemText( IDC_16_STATIC_ZIP_PREVIEW, l_csPreview );
}

void CEAction7ZipDlg::DestinationAdd() 
{
	mp_ceAction->GetDestinationFolders()->AddNew( TYPE_FOLDER, 1, &m_ctrlListDestination );
}

void CEAction7ZipDlg::SourceAdd() 
{
	mp_ceAction->GetSourceFolders()->AddNew( TYPE_FOLDER, 1, &m_ctrlListSource );
}

void CEAction7ZipDlg::SourceFolderEdit() 
{
	if ((( GetKeyState( VK_LSHIFT ) & 0x8000 ) == 0x8000 ) || (( GetKeyState( VK_RSHIFT ) & 0x8000 ) == 0x8000 ))
	{
		mp_ceAction->GetSourceFolders()->EditEntry( &m_ctrlListSource , 1 );
	}
	else
	{
		mp_ceAction->GetSourceFolders()->EditEntry( &m_ctrlListSource , 0 );
	}
}

void CEAction7ZipDlg::OnOK() 
{
	if ( CheckAndSaveAlias())
	{
		mp_ceAction->SetOptionOnlyNewAndModified( m_boolOnlyNewModified );
		mp_ceAction->SetOptionCopyFullSourceEveryType( m_ctrlComboBoxFullType.GetCurSel());
		mp_ceAction->SetOptionCopyFullSourceEveryValue( m_dwordFullEveryValue );

		CEActionDialog ::OnOK();
	}
}

void CEAction7ZipDlg::DblClickListSource(NMHDR* /*pNMHDR*/, LRESULT* pResult) 
{
	SourceFolderEdit();	
	*pResult = 0;
}

void CEAction7ZipDlg::DblClickListDestination(NMHDR* /*pNMHDR*/, LRESULT* pResult) 
{
	DestinationEdit();
	*pResult = 0;
}

void CEAction7ZipDlg::SourceDelete() 
{
	mp_ceAction->GetSourceFolders()->DeleteEntryPlus( &m_ctrlListSource );
}

void CEAction7ZipDlg::DestinationDelete() 
{
	mp_ceAction->GetDestinationFolders()->DeleteEntryPlus( &m_ctrlListDestination );	
}

void CEAction7ZipDlg::OnButtonHelp() 
{
	ShellExecute(GetDesktopWindow()->m_hWnd, _T("open"), _T("HH.EXE"), _T("ms-its:backuptime.chm::/html/action-zip.html"), NULL,SW_SHOWDEFAULT );
}

void CEAction7ZipDlg::DestinationAddDynamic() 
{
	mp_ceAction->GetDestinationFolders()->AddNew( TYPE_FOLDER_DYNAMIC, 1, &m_ctrlListDestination );
}

void CEAction7ZipDlg::DestinationEdit() 
{
	if ((( GetKeyState( VK_LSHIFT ) & 0x8000 ) == 0x8000 ) || (( GetKeyState( VK_RSHIFT ) & 0x8000 ) == 0x8000 ))
	{
		mp_ceAction->GetDestinationFolders()->EditEntry( &m_ctrlListDestination , 0 );
	}
	else
	{
		mp_ceAction->GetDestinationFolders()->EditEntry( &m_ctrlListDestination , 1 );
	}
}

void CEAction7ZipDlg::OnChangeZipName() 
{
	ShowPreview();
}

void CEAction7ZipDlg::OnChangeDestination(NMHDR* /*pNMHDR*/, LRESULT* pResult) 
{
/*	NM_LISTVIEW* pNMListView = (NM_LISTVIEW*)pNMHDR;*/
	ChangeDestinationSelection();
	*pResult = 0;
}

void CEAction7ZipDlg::ChangeDestinationSelection()
{
	BOOL l_boolEnableDelete = FALSE;
	LPENTRY lp_ceEntry = mp_ceAction->GetDestinationFolders()->GetEntryFromList( &m_ctrlListDestination );
	if ( lp_ceEntry != NULL )
	{
		l_boolEnableDelete = TRUE;
	}
	EnableControl( l_boolEnableDelete, IDC_16_BUTTON_DESTINATION_EDIT );
	EnableControl( l_boolEnableDelete, IDC_16_BUTTON_DESTINATION_DELETE );
}

void CEAction7ZipDlg::ChangeSourceSelection()
{
	BOOL l_boolEnableEditDelete = FALSE;
	LPENTRY lp_ceEntry = mp_ceAction->GetDestinationFolders()->GetEntryFromList( &m_ctrlListSource );
	if ( lp_ceEntry != NULL )
	{
		l_boolEnableEditDelete = TRUE;
	}
	EnableControl( l_boolEnableEditDelete, IDC_16_BUTTON_SOURCE_EDIT );
	EnableControl( l_boolEnableEditDelete, IDC_16_BUTTON_SOURCE_DELETE );
}

void CEAction7ZipDlg::OnChangeSource(NMHDR* /*pNMHDR*/, LRESULT* pResult) 
{
	ChangeSourceSelection();
	*pResult = 0;
}

void CEAction7ZipDlg::OnButtonSourceCustom() 
{
	mp_ceAction->GetSourceFolders()->AddNew( TYPE_FOLDER_CUSTOM, 1, &m_ctrlListSource );
}

void CEAction7ZipDlg::OnRclickListSource(NMHDR* /*pNMHDR*/, LRESULT* pResult) 
{
	mp_ceAction->GetSourceFolders()->ContextMenu( &m_ctrlListSource , this );	
	*pResult = 0;
}

void CEAction7ZipDlg::OnRclickListDestination(NMHDR* /*pNMHDR*/, LRESULT* pResult) 
{
	mp_ceAction->GetDestinationFolders()->ContextMenu( &m_ctrlListDestination , this );	
	*pResult = 0;
}

void  CEAction7ZipDlg::ReCalculateLayout()
{
	int l_intDx, l_intDy;
	GetNewOffset( l_intDx, l_intDy );

	MoveSizeLeft( IDC_16_BUTTON_HELP , l_intDx );
	MoveSizeSize( IDC_16_LIST_SOURCE , l_intDx, l_intDy );
	MoveSizeTopWidth( IDC_16_STATIC_01 , l_intDy , l_intDx );
	MoveSizeTopWidth( IDC_16_LIST_DESTINATION , l_intDy , l_intDx );
	MoveSizeTop( IDC_16_BUTTON_DESTINATION_ADD , l_intDy );
	MoveSizeTop( IDC_16_BUTTON_DESTINATION_ADD_DYNAMIC , l_intDy );
	MoveSizeTop( IDC_16_BUTTON_DESTINATION_EDIT , l_intDy );
	MoveSizeTop( IDC_16_BUTTON_DESTINATION_DELETE , l_intDy );

	MoveSizeTop( IDC_16_STATIC_ZIP_NAME , l_intDy );
	MoveSizeTop( IDC_16_STATIC_ZIP_PREVIEW_TXT, l_intDy );

	MoveSizeTopWidth( IDC_16_CHECK_ONLY_NEW_MODIFIED, l_intDy, l_intDx );
	MoveSizeTop( IDC_16_EDIT_FULL_VALUE, l_intDy );
	MoveSizeTop( IDC_16_COMBO_FULL_TYPE, l_intDy );
	MoveSizeTopWidth( IDC_16_STATIC_04, l_intDy, l_intDx );

	MoveSizeTopWidth( IDC_EDIT_INFO, l_intDy, l_intDx );
	MoveSizeTopWidth( IDC_16_STATIC_ZIP_PREVIEW, l_intDy, l_intDx );

	MoveSizeTopWidth( IDC_16_STATIC_SEPARATOR1 , l_intDy , l_intDx );
	MoveSizeTopWidth( IDC_16_STATIC_SEPARATOR2 , l_intDy , l_intDx );
	MoveSizeTop( IDC_16_STATIC_02 , l_intDy );
	MoveSizeTop( IDC_16_STATIC_03 , l_intDy );
	MoveSizeTopWidth( IDC_EDIT_ALIAS , l_intDy , l_intDx );
	MoveSizeTopWidth( IDC_EDIT_DESCRIPTION , l_intDy , l_intDx );
	MoveSizePos( IDOK , l_intDx, l_intDy );
	MoveSizePos( IDCANCEL , l_intDx, l_intDy );

	InvalidateAllControls();
}

void CEAction7ZipDlg::OnCheckOnlyNewModified() 
{
	if ( Core()->GetRunTimeSet()->m_dwordRegNumber == 0 )
	{
		Core()->GetLanguage()->Warning( 0x2F );
		UpdateData( TRUE );
		m_boolOnlyNewModified = FALSE;
		UpdateData( FALSE );
		
		
	}		
}
