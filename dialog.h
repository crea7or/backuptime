// Document modified at : Sunday, December 01, 2002 07:44:08 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

class CEDialog : public CDialog
{
  // Construction
public:
  CEDialog( UINT l_uintDlgID, CWnd* pParent = NULL );   // standard constructor

  // Dialog Data
  //{{AFX_DATA( CEDialog )
    // NOTE: the ClassWizard will add data members here
  //}}AFX_DATA

  virtual void OnButtonHelp() = 0;
  void ShowAboutBox();
  void EnableControl( const BOOL l_boolEnable, const UINT l_uintCtrlID );

  void WndOnTop( const BOOL l_boolAction ); // Put window on top
  void WndResetPosition(); // Show window in top left corner
  void WndMinimize();
  void WndShow(); // Show window
  virtual void Tray( const DWORD l_dwordFlag, const HICON l_hIcon, LPCWSTR lp_strToolTip );
  virtual void TrayRightClick();
  virtual void TrayLeftClick();
  LRESULT TrayIconNotify( WPARAM, LPARAM lParam );
  LRESULT OnTaskbarCreated( WPARAM, LPARAM );
  BOOL IsOnScreen();
  BOOL IsScreenSaver();

  INT_PTR DoModal();
  INT_PTR OnToolHitTest( CPoint l_cpPoint, TOOLINFO*  lp_tiToolInfo ) const;

  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL( CEDialog )
public:
  virtual void WinHelp( DWORD dwData, UINT nCmd = HELP_CONTEXT );
protected:
  virtual void DoDataExchange( CDataExchange* pDX );    // DDX/DDV support
  //}}AFX_VIRTUAL

// Implementation
protected:

  virtual BOOL SendTrayNotification(DWORD message, PNOTIFYICONDATA data);

  BOOL	m_boolHiddenWindow;
  BOOL	systemTrayIcon;
  HICON trayIcon = NULL; // the last icon and tooltip shown, to restore them
  CString trayToolTip;
  BOOL	m_boolAllowResize;
  LPDWORD mp_dwordToolTips;
  CRect m_mfcMainWindowRect;
  int m_intMinWidth, m_intMinHeight;

protected:

  void SetCurrentMinSize();
  BOOL m_boolMainWindow;

  // Generated message map functions
  //{{AFX_MSG( CEDialog )
  virtual BOOL OnInitDialog();
  afx_msg void OnSysCommand( UINT nID, LPARAM lParam );
  afx_msg HCURSOR OnQueryDragIcon();
  afx_msg void OnGetMinMaxInfo( MINMAXINFO *lpMMI );
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
