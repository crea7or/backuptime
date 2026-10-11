// Document modified at : Thursday, July 03, 2003 02:48:33 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "CECheckStatic.h"
#include "CEDialog.h"
#include "event_device.h"
#include "resource.h"

class EventDeviceDialog : public CEDialog {
  // Construction

 public:

  EventDeviceDialog(LPEVENTDEVICE, CWnd* pParent = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(EventDeviceDialog)
  enum { IDD = IDD_20_EVENT_DEVICE };

  CButtonST helpButton;
  CEdit nameFilterControl;
  CString eventAlias;
  CString eventDescription;
  CString deviceNameMask;
  //}}AFX_DATA


  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(EventDeviceDialog)

 protected:

  virtual void DoDataExchange(CDataExchange* pDX);  // DDX/DDV support
                                                    //}}AFX_VIRTUAL

  // Implementation

 protected:

  BOOL checkNameMask;
  BOOL checkDeviceConnected;
  BOOL checkDeviceDisconnected;

  LPEVENTDEVICE eventPtr;
  CString oldAlias;

  // Generated message map functions
  //{{AFX_MSG(EventDeviceDialog)
  virtual BOOL OnInitDialog();
  virtual void OnCancel();
  virtual void OnOK();
  afx_msg void OnCheckNameFilter();
  afx_msg void OnButtonHelp();
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
