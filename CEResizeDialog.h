// Document modified at : Thursday, December 05, 2002 04:56:17 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

class CEResizeDialog : public CEDialog
{
// Construction
public:
	CEResizeDialog( UINT l_uintDlgID , CWnd* pParent = NULL );   // standard constructor

// Dialog Data
	//{{AFX_DATA(CEResizeDialog)
	//}}AFX_DATA

	virtual void ReCalculateLayout() = 0;

// Overrides
	// ClassWizard generated virtual function overrides
	//{{AFX_VIRTUAL(CEResizeDialog)
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support
	//}}AFX_VIRTUAL

// Implementation
protected:

	void SetWindowSettingsStructure( WINDOW_SETTINGS*  lp_stWindowSettings )
	{
		mp_stWindowSettings = lp_stWindowSettings;
	};

//	HDWP MoveSizeDefer( HDWP l_hWinPosInfo, UINT l_uintID, int l_intDx, int l_intDy, int l_intDxW, int l_intDyH , UINT l_uintFlags = SWP_NOZORDER );

	WINDOW_SETTINGS* mp_stWindowSettings;

	void SetWindowRectangle();
	void GetNewOffset( int& l_intDx, int& l_intDy );

	CWnd* GetAddControl( UINT l_uintID, CRect* );
	void MoveSizeControl( UINT l_uintID, int l_intDx, int l_intDy, int l_intDxW, int l_intDyH );
	
	void MoveSizeWidth( UINT l_uintID, int l_intDxW );
	void MoveSizeTop( UINT l_uintID, int l_intDy );
	void MoveSizeLeft( UINT l_uintID, int l_intDx );
	void MoveSizeTopWidth( UINT l_uintID, int l_intDy, int l_intDxW );
	void MoveSizePos( UINT l_uintID, int l_intDx, int l_intDy );
	void MoveSizeSize( UINT l_uintID, int l_intDx, int l_intDy );

	void InvalidateAllControls();
	void CleanWnds()
	{
		m_caWnds.RemoveAll();
	};

	CArray < CWnd* , CWnd* > m_caWnds;

	// Generated message map functions
	//{{AFX_MSG(CEResizeDialog)
	virtual BOOL OnInitDialog();
	virtual void OnOK();
	virtual void OnCancel();
	afx_msg void OnSize(UINT nType, int cx, int cy);
	afx_msg void OnClose();
	//}}AFX_MSG
	DECLARE_MESSAGE_MAP()
};
