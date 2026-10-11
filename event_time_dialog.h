// Document modified at : Thursday, July 03, 2003 02:48:33 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include <afxcmn.h>
#include <afxdtctl.h>  // MFC support for Internet Explorer 4 Common Controls

#include "CECheckStatic.h"
#include "CEDialog.h"
#include "event_time.h"
#include "resource.h"

class EventTimeDialog : public CEDialog {
  // Construction

 public:

  EventTimeDialog(LPEVENTTIME, CWnd* pParent = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(EventTimeDialog)
  enum { IDD = IDD_06_EVENT_TIME };

  CButtonST m_ctrlButtonHelp06;
  CDateTimeCtrl m_mfcDateTimeCtrl;
  CECheckStatic m_ctrlPeriodicity;
  CECheckStatic m_ctrlDaysOfWeek;
  CString m_csAlias;
  CString m_csDescription;
  BOOL m_boolFriday;
  BOOL m_boolMonday;
  BOOL m_boolSunday;
  BOOL m_boolSaturday;
  BOOL m_boolThursday;
  BOOL m_boolTuesday;
  BOOL m_boolWednesday;
  CTime m_mfcTimeCtrl;
  CTime m_mfcDateCtrl;
  int m_intDaysCount;
  int m_intHoursCount;
  int m_intMinutesCount;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(EventTimeDialog)

 protected:

  virtual void DoDataExchange(CDataExchange* pDX);  // DDX/DDV support
                                                    //}}AFX_VIRTUAL

  // Implementation

 protected:

  LPEVENTTIME mp_ceEvent;
  CString m_csOldAlias;
  int m_intPereodicitySelection;

  // Generated message map functions
  //{{AFX_MSG(EventTimeDialog)
  virtual BOOL OnInitDialog();
  virtual void OnCancel();
  virtual void OnOK();
  afx_msg void OnButtonHelp();
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
