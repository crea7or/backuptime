// Document modified at : Saturday, August 03, 2002 12:53:02 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "CEActionSendMessage.h"
#include "CEActionDialog.h"

class CEActionSendMessageDlg : public CEActionDialog
{
// Construction
public:
	CEActionSendMessageDlg( LPACTIONSENDMESSAGE lp_ceAction , CWnd* pParent = NULL);   // standard constructor

// Dialog Data
	//{{AFX_DATA(CEActionSendMessageDlg)
	enum { IDD = IDD_13_ACTION_SENDMESSAGE };
	CButtonST	m_ctrlButtonHelp13;
	CString	m_csText;
	//}}AFX_DATA

	LPACTIONSENDMESSAGE mp_ceActionSendMessage;


// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CEActionSendMessageDlg)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	// Generated message map functions
	//{{AFX_MSG(CEActionSendMessageDlg)
	virtual void OnOK();
	virtual BOOL OnInitDialog();
	afx_msg void OnButtonHelp();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};

