// Document modified at : Tuesday, December 10, 2002 03:49:08 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEResizeDialog.cpp : implementation file
#include "stdafx.h"
#include "CEResizeDialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

CEResizeDialog::CEResizeDialog( UINT l_uintDlgID , CWnd* pParent )	: CEDialog( l_uintDlgID, pParent )
{
	mp_stWindowSettings = NULL;
	//{{AFX_DATA_INIT(CEResizeDialog)
		// NOTE: the ClassWizard will add member initialization here
	//}}AFX_DATA_INIT
}


void CEResizeDialog::DoDataExchange(CDataExchange* pDX)
{
	CEDialog::DoDataExchange(pDX);
	//{{AFX_DATA_MAP(CEResizeDialog)
		// NOTE: the ClassWizard will add DDX and DDV calls here
	//}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CEResizeDialog, CEDialog)
	//{{AFX_MSG_MAP(CEResizeDialog)
	ON_WM_SIZE()
	ON_WM_CLOSE()
	//}}AFX_MSG_MAP
END_MESSAGE_MAP()

/////////////////////////////////////////////////////////////////////////////
// CEResizeDialog message handlers

BOOL CEResizeDialog::OnInitDialog() 
{
	CEDialog::OnInitDialog();
	
	GetWindowRect( m_mfcMainWindowRect );
	m_intMinHeight = m_mfcMainWindowRect.Height();
	m_intMinWidth = m_mfcMainWindowRect.Width();

	if ( mp_stWindowSettings != NULL )
	{
		if ( mp_stWindowSettings->m_byteValid > 0 )
		{
			MoveWindow( mp_stWindowSettings->m_intXpos, mp_stWindowSettings->m_intYpos , mp_stWindowSettings->m_intXwidth , mp_stWindowSettings->m_intYheight , FALSE );
		}
	}

	m_boolAllowResize =	TRUE;
	ReCalculateLayout();
	

	return TRUE; 
}

void CEResizeDialog::OnSize(UINT nType, int cx, int cy) 
{
	CEDialog::OnSize(nType, cx, cy);
	if (( nType != SIZE_MINIMIZED ) && ( m_boolAllowResize == TRUE ))
	{
		if ( cx != 0 && cy != 0 )
		{
			ReCalculateLayout();
		}
	}
}

void CEResizeDialog::OnClose() 
{
//	SetWindowRectangle();	
	CEDialog::OnClose();
}

void CEResizeDialog::OnOK()
{
	SetWindowRectangle();
	CEDialog::OnOK();
}

void CEResizeDialog::OnCancel()
{
	SetWindowRectangle();
	CEDialog::OnCancel();
}


void CEResizeDialog::GetNewOffset( int& l_intDx, int& l_intDy )
{
	CRect l_mfcRectCtrl;
	l_mfcRectCtrl = m_mfcMainWindowRect;
	SetWindowRectangle();

	CleanWnds();	

	l_intDx = m_mfcMainWindowRect.Width() - l_mfcRectCtrl.Width();
	l_intDy = m_mfcMainWindowRect.Height() - l_mfcRectCtrl.Height();
}

void CEResizeDialog::SetWindowRectangle()
{
	GetWindowRect(  m_mfcMainWindowRect );
	if ( IsOnScreen())
	{
		if ( mp_stWindowSettings != NULL )
		{
			mp_stWindowSettings->m_byteValid = 1;
			mp_stWindowSettings->m_intXpos = m_mfcMainWindowRect.left;
			mp_stWindowSettings->m_intXwidth = m_mfcMainWindowRect.Width();
			mp_stWindowSettings->m_intYpos = m_mfcMainWindowRect.top;
			mp_stWindowSettings->m_intYheight = m_mfcMainWindowRect.Height();
		}
	}
}

CWnd* CEResizeDialog::GetAddControl( UINT l_uintID, CRect* lp_mfcRect )
{
	CWnd* lp_mfcWnd; 
	lp_mfcWnd = GetDlgItem( l_uintID );
	lp_mfcWnd->GetWindowRect( *lp_mfcRect );
	ScreenToClient( *lp_mfcRect );
	m_caWnds.Add( lp_mfcWnd );
	return lp_mfcWnd;
}

void CEResizeDialog::MoveSizeControl( UINT l_uintID, int l_intDx, int l_intDy, int l_intDxW, int l_intDyH )
{
	CRect l_mfcRect;
	CWnd* lp_mfcWnd = GetAddControl( l_uintID, &l_mfcRect );
	lp_mfcWnd->MoveWindow( l_mfcRect.left +l_intDx  , l_mfcRect.top + l_intDy, l_mfcRect.Width() + l_intDxW, l_mfcRect.Height() + l_intDyH ); 
}

void CEResizeDialog::InvalidateAllControls()
{
	int l_intSize = m_caWnds.GetSize();
	for ( int l_intIndex = 0; l_intIndex < l_intSize; l_intIndex ++ )
	{
		m_caWnds.GetAt( l_intIndex )->Invalidate();
	}
}

void CEResizeDialog::MoveSizeTop( UINT l_uintID, int l_intDy )
{
	MoveSizeControl( l_uintID, 0, l_intDy, 0, 0 );
}

void CEResizeDialog::MoveSizePos( UINT l_uintID, int l_intDx, int l_intDy )
{
	MoveSizeControl( l_uintID, l_intDx, l_intDy, 0, 0 );
}

void CEResizeDialog::MoveSizeWidth( UINT l_uintID, int l_intDxW )
{
	MoveSizeControl( l_uintID, 0, 0, l_intDxW, 0 );
}

void CEResizeDialog::MoveSizeSize( UINT l_uintID, int l_intDxW, int l_intDyH )
{
	MoveSizeControl( l_uintID, 0, 0, l_intDxW, l_intDyH );
}

void CEResizeDialog::MoveSizeTopWidth( UINT l_uintID, int l_intDy, int l_intDxW )
{
	MoveSizeControl( l_uintID, 0, l_intDy, l_intDxW, 0 );
}

void CEResizeDialog::MoveSizeLeft( UINT l_uintID, int l_intDx )
{
	MoveSizeControl( l_uintID, l_intDx, 0, 0, 0 );
}
/*
HDWP CEResizeDialog::MoveSizeDefer( HDWP l_hWinPosInfo, UINT l_uintID, int l_intDx, int l_intDy, int l_intDxW, int l_intDyH, UINT l_uintFlags )
{
	HDWP l_hdwpResult;
	CRect l_mfcRect;
	CWnd* lp_mfcWnd = GetAddControl( l_uintID, &l_mfcRect );
	l_hdwpResult = DeferWindowPos( l_hWinPosInfo, lp_mfcWnd->m_hWnd, NULL,  l_mfcRect.left +l_intDx  , l_mfcRect.top + l_intDy, l_mfcRect.Width() + l_intDxW, l_mfcRect.Height() + l_intDyH , l_uintFlags ); // SWP_NOZORDER | SWP_NOCOPYBITS );
	return l_hdwpResult;
}
*/