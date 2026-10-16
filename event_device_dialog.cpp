// Document modified at : Sunday, January 24, 2010 4:03:06 AM , by user : Pavel Sokolov , from computer : CREA7OR
// EventDeviceDialog.cpp : implementation file
#include "stdafx.h"

#include "event_device_dialog.h"

#include "resource.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


DWORD g_controls020[] = {
    LNG_COMMON_OK, IDOK, LNG_COMMON_CANCEL, IDCANCEL, LNG_COMMON_ALIAS, IDC_20_STATIC_03, LNG_COMMON_DESCRIPTION, IDC_20_STATIC_04, 0};

DWORD g_tool_tips020[] = {LNG_TOOLTIP_COMMON_HELP_BUTTON, IDC_20_BUTTON_HELP, 0};

EventDeviceDialog::EventDeviceDialog(EventDevicePointer edit_event, CWnd* parent_window) : CEDialog(EventDeviceDialog::IDD, parent_window) {
  tool_tips_ = g_tool_tips020;
  event_ = edit_event;
  //{{AFX_DATA_INIT( EventDeviceDialog )
  //}}AFX_DATA_INIT
  event_alias_ = event_->GetAlias();
  event_description_ = event_->GetDescription();
  old_alias_ = event_alias_;
  device_name_mask_ = event_->GetDeviceName();

  check_name_mask_ = !device_name_mask_.IsEmpty();
  check_device_connected_ = event_->GetStateFilter(DeviceState::CONNECTED);
  check_device_disconnected_ = event_->GetStateFilter(DeviceState::DISCONNECTED);
}

void EventDeviceDialog::DoDataExchange(CDataExchange* data_exchange) {
  CEDialog::DoDataExchange(data_exchange);
  //{{AFX_DATA_MAP( EventDeviceDialog )
  DDX_Control(data_exchange, IDC_20_BUTTON_HELP, help_button_);
  DDX_Control(data_exchange, IDC_20_EDIT_NAME, name_filter_control_);
  DDX_Text(data_exchange, IDC_20_EDIT_NAME, device_name_mask_);
  DDX_Text(data_exchange, IDC_EDIT_ALIAS, event_alias_);
  DDX_Text(data_exchange, IDC_EDIT_DESCRIPTION, event_description_);
  DDX_Check(data_exchange, IDC_20_CHECK_NAME, check_name_mask_);
  DDX_Check(data_exchange, IDC_20_CHECK_CONNECTED, check_device_connected_);
  DDX_Check(data_exchange, IDC_20_CHECK_DISCONNECTED, check_device_disconnected_);
  //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(EventDeviceDialog, CEDialog)
//{{AFX_MSG_MAP( EventDeviceDialog )
ON_BN_CLICKED(IDC_20_BUTTON_HELP, &EventDeviceDialog::OnButtonHelp)
ON_BN_CLICKED(IDC_20_CHECK_NAME, &EventDeviceDialog::OnCheckNameFilter)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL EventDeviceDialog::OnInitDialog() {
  CEDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow(this, g_controls020);

  OnCheckNameFilter();

  help_button_.SetIcon(IDI_ICON_HELP_SMALL);

  return TRUE;
}

void EventDeviceDialog::OnCancel() {
  CEDialog::OnCancel();
}

void EventDeviceDialog::OnOK() {
  if (!UpdateData())
    return;

  if (old_alias_ != event_alias_ && event_alias_.IsEmpty()) {
    if (device_name_mask_.IsEmpty()) {
      event_alias_ = L"Device detector";
    } else {
      event_alias_ = device_name_mask_;
    }
  }
  event_->SetAlias(event_alias_);
  event_->SetDescription(event_description_);

  if (check_name_mask_) {
    event_->SetDeviceName(device_name_mask_);
  } else {
    event_->SetDeviceName(L"");
  }

  // flags always set/reset no need to clear
  event_->SetStateFilter(DeviceState::CONNECTED, check_device_connected_);
  event_->SetStateFilter(DeviceState::DISCONNECTED, check_device_disconnected_);

  CEDialog::OnOK();
}

void EventDeviceDialog::OnCheckNameFilter() {
  UpdateData();
  name_filter_control_.EnableWindow(check_name_mask_);
}

void EventDeviceDialog::OnButtonHelp() {
  ShellExecute(GetDesktopWindow()->m_hWnd,
               _T( "open" ),
               _T( "HH.EXE" ),
               _T( "ms-its:backuptime.chm::/html/event-device-editor.html" ),
               NULL,
               SW_SHOWDEFAULT);
}
