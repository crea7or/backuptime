// Document modified at : Thursday, July 03, 2003 02:53:10 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CENewScheduleDlg.cpp : implementation file
//

#include "stdafx.h"

#include "CENewScheduleDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

CENewScheduleDlg::CENewScheduleDlg(SchedulePointer lp_ceSchedule, CWnd* pParent /*=NULL*/)
    : CEResizeDialog(CENewScheduleDlg::IDD, pParent) {
  mp_ceSchedule = lp_ceSchedule;
  //{{AFX_DATA_INIT(CENewScheduleDlg)
  m_csAlias = _T("");
  m_csDescription = _T("");
  //}}AFX_DATA_INIT
  Core()->GetLanguage()->GetString(LNG_MESSAGE_NEW_SCHEDULE, &m_csAlias);
}

void CENewScheduleDlg::DoDataExchange(CDataExchange* pDX) {
  CEResizeDialog::DoDataExchange(pDX);
  //{{AFX_DATA_MAP(CENewScheduleDlg)
  DDX_Control(pDX, IDC_1A_LIST, m_ctrlListOfActions);
  DDX_Text(pDX, IDC_EDIT_ALIAS, m_csAlias);
  DDX_Text(pDX, IDC_EDIT_DESCRIPTION, m_csDescription);
  //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CENewScheduleDlg, CEResizeDialog)
//{{AFX_MSG_MAP(CENewScheduleDlg)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL CENewScheduleDlg::OnInitDialog() {
  CEResizeDialog::OnInitDialog();


  return TRUE;
}
