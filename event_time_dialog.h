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

  EventTimeDialog(EventTimePointer, CWnd* parent_window = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(EventTimeDialog)
  enum { IDD = IDD_06_EVENT_TIME };

  CButtonST button_help06_;
  CDateTimeCtrl date_time_ctrl_;
  CECheckStatic periodicity_;
  CECheckStatic days_of_week_;
  CString alias_;
  CString description_;
  BOOL friday_;
  BOOL monday_;
  BOOL sunday_;
  BOOL saturday_;
  BOOL thursday_;
  BOOL tuesday_;
  BOOL wednesday_;
  CTime time_ctrl_;
  CTime date_ctrl_;
  int days_count_;
  int hours_count_;
  int minutes_count_;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(EventTimeDialog)

 protected:

  void DoDataExchange(CDataExchange* data_exchange) override;  // DDX/DDV support
                                                               //}}AFX_VIRTUAL

  // Implementation

 protected:

  EventTimePointer event_;
  CString old_alias_;
  int periodicity_selection_;

  // Generated message map functions
  //{{AFX_MSG(EventTimeDialog)
  BOOL OnInitDialog() override;
  void OnCancel() override;
  void OnOK() override;
  afx_msg void OnButtonHelp() override;
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
