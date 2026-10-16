// Document modified at : Thursday, July 03, 2003 02:47:43 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

class CENewScheduleDlg : public CEResizeDialog {
  // Construction

 public:

  CENewScheduleDlg(SchedulePointer lp_ceSchedule, CWnd* pParent = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(CENewScheduleDlg)
  enum { IDD = IDD_1A_NEW_SCHEDULE };

  CEListCtrl m_ctrlListOfActions;
  CString m_csAlias;
  CString m_csDescription;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(CENewScheduleDlg)

 protected:

  virtual void DoDataExchange(CDataExchange* pDX);  // DDX/DDV support
                                                    //}}AFX_VIRTUAL

  // Implementation

 protected:

  SchedulePointer mp_ceSchedule;

  // Generated message map functions
  //{{AFX_MSG(CENewScheduleDlg)
  virtual BOOL OnInitDialog();
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
