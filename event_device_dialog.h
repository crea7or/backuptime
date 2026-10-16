// Document modified at : Thursday, July 03, 2003 02:48:33 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "CECheckStatic.h"
#include "CEDialog.h"
#include "event_device.h"
#include "resource.h"

class EventDeviceDialog : public CEDialog {
  // Construction

 public:

  EventDeviceDialog(EventDevicePointer, CWnd* parent_window = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(EventDeviceDialog)
  enum { IDD = IDD_20_EVENT_DEVICE };

  CButtonST help_button_;
  CEdit name_filter_control_;
  CString event_alias_;
  CString event_description_;
  CString device_name_mask_;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(EventDeviceDialog)

 protected:

  void DoDataExchange(CDataExchange* data_exchange) override;  // DDX/DDV support
                                                               //}}AFX_VIRTUAL

  // Implementation

 protected:

  BOOL check_name_mask_;
  BOOL check_device_connected_;
  BOOL check_device_disconnected_;

  EventDevicePointer event_;
  CString old_alias_;

  // Generated message map functions
  //{{AFX_MSG(EventDeviceDialog)
  BOOL OnInitDialog() override;
  void OnCancel() override;
  void OnOK() override;
  afx_msg void OnCheckNameFilter();
  afx_msg void OnButtonHelp() override;
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
