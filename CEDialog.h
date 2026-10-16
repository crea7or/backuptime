// Document modified at : Sunday, December 01, 2002 07:44:08 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

class CEDialog : public CDialog {
  // Construction

 public:

  CEDialog(UINT dialog_id, CWnd* parent_window = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA( CEDialog )
  // NOTE: the ClassWizard will add data members here
  //}}AFX_DATA

  virtual void OnButtonHelp() = 0;
  void ShowAboutBox();
  void EnableControl(const BOOL enable, const UINT ctrl_id);

  void WndOnTop(const BOOL action);  // Put window on top
  void WndResetPosition();           // Show window in top left corner
  void WndMinimize();
  void WndShow();  // Show window
  virtual void Tray(const DWORD flag, const HICON icon, LPCWSTR tool_tip);
  virtual void TrayRightClick();
  virtual void TrayLeftClick();
  LRESULT TrayIconNotify(WPARAM, LPARAM lParam);
  BOOL IsOnScreen();
  BOOL IsScreenSaver();

  INT_PTR DoModal() override;
  INT_PTR OnToolHitTest(CPoint point, TOOLINFO* tool_info) const override;

  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL( CEDialog )

 public:

  virtual void WinHelp(DWORD dw_data, UINT n_cmd = HELP_CONTEXT);

 protected:

  void DoDataExchange(CDataExchange* data_exchange) override;  // DDX/DDV support
                                                               //}}AFX_VIRTUAL

  // Implementation

 protected:

  BOOL hidden_window_;
  BOOL system_tray_icon_;
  BOOL allow_resize_;
  LPDWORD tool_tips_;
  CRect main_window_rect_;
  int min_width_, min_height_;

 protected:

  void SetCurrentMinSize();
  BOOL main_window_;

  // Generated message map functions
  //{{AFX_MSG( CEDialog )
  BOOL OnInitDialog() override;
  afx_msg void OnSysCommand(UINT n_id, LPARAM lParam);
  afx_msg HCURSOR OnQueryDragIcon();
  afx_msg void OnGetMinMaxInfo(MINMAXINFO* lp_mmi);
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
