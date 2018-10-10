// Document modified at : Sunday, December 01, 2002 04:25:06 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEActionDialog.cpp : implementation file
#include "stdafx.h"
#include "CEActionDialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

CEActionDialog::CEActionDialog( ACTION_DLG_FLAG l_enFlags, LPACTION lp_ceAction, UINT l_uintDlgID, CWnd* pParent /*=NULL*/ ) : CEResizeDialog( l_uintDlgID, pParent )
{
  //{{AFX_DATA_INIT(CEActionDialog)
  //}}AFX_DATA_INIT
  m_enFlags = l_enFlags;
  mp_ceSmplAction = lp_ceAction;
  m_csAlias = mp_ceSmplAction->GetAlias();
  m_csDescription = mp_ceSmplAction->GetDescription();
  m_csInfo = mp_ceSmplAction->GetInfo();
}

void CEActionDialog::DoDataExchange( CDataExchange* pDX )
{
  CEResizeDialog::DoDataExchange( pDX );
  //{{AFX_DATA_MAP(CEActionDialog)
  DDX_Text( pDX, IDC_EDIT_ALIAS, m_csAlias );
  DDV_MaxChars( pDX, m_csAlias, 32 );
  DDX_Text( pDX, IDC_EDIT_DESCRIPTION, m_csDescription );
  DDV_MaxChars( pDX, m_csDescription, 256 );
  if (( m_enFlags & DO_NOT_USE_INFO ) == 0 )
  {
    DDX_Text( pDX, IDC_EDIT_INFO, m_csInfo );
    DDV_MaxChars( pDX, m_csInfo, 256 );
  }
  //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP( CEActionDialog, CEResizeDialog )
  //{{AFX_MSG_MAP(CEActionDialog)
    // NOTE: the ClassWizard will add message map macros here
  //}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL CEActionDialog::CheckAndSaveAlias()
{
  BOOL l_boolResult = FALSE;
  UpdateData();
  if ( !m_csAlias.IsEmpty())
  {
    mp_ceSmplAction->SetAlias( m_csAlias );
    mp_ceSmplAction->SetDescription( m_csDescription );
    mp_ceSmplAction->SetInfo( m_csInfo );
    l_boolResult = TRUE;
  }
  else
  {
    Core()->GetLanguage()->Warning( 0x03 );
  }
  return l_boolResult;
}