// Document modified at : Sunday, January 24, 2010 4:03:06 AM , by user : Pavel Sokolov , from computer : CREA7OR
// EventDeviceDialog.cpp : implementation file
#include "stdafx.h"
#include "resource.h"
#include "event_device_dialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define THIS_WND	0x20

DWORD gControls020[] =
{
  0x0200, IDOK,
  0x0201, IDCANCEL,
  0x0202, IDC_20_STATIC_03,
  0x0203, IDC_20_STATIC_04,
  0
};

DWORD gToolTips020[] =
{
  0xA000, IDC_20_BUTTON_HELP,
  0
};

EventDeviceDialog::EventDeviceDialog( LPEVENTDEVICE editEventPtr, CWnd* pParent ) : CEDialog( EventDeviceDialog::IDD, pParent )
{
  mp_dwordToolTips = gToolTips020;
  eventPtr = editEventPtr;
  //{{AFX_DATA_INIT( EventDeviceDialog )
  //}}AFX_DATA_INIT
  eventAlias = eventPtr->GetAlias();
  eventDescription = eventPtr->GetDescription();
  oldAlias = eventAlias;
  deviceNameMask = eventPtr->GetDeviceName();

  checkNameMask = !deviceNameMask.IsEmpty();
  checkDeviceConnected = eventPtr->GetStateFilter( DEVICE_STATE::CONNECTED );
  checkDeviceDisconnected = eventPtr->GetStateFilter( DEVICE_STATE::DISCONNECTED );
}

void EventDeviceDialog::DoDataExchange( CDataExchange* pDX )
{
  CEDialog::DoDataExchange( pDX );
  //{{AFX_DATA_MAP( EventDeviceDialog )
  DDX_Control( pDX, IDC_20_BUTTON_HELP, helpButton );
  DDX_Control( pDX, IDC_20_EDIT_NAME, nameFilterControl );
  DDX_Text( pDX, IDC_20_EDIT_NAME, deviceNameMask );
  DDX_Text( pDX, IDC_EDIT_ALIAS, eventAlias );
  DDX_Text( pDX, IDC_EDIT_DESCRIPTION, eventDescription );
  DDX_Check( pDX, IDC_20_CHECK_NAME, checkNameMask );
  DDX_Check( pDX, IDC_20_CHECK_CONNECTED, checkDeviceConnected );
  DDX_Check( pDX, IDC_20_CHECK_DISCONNECTED, checkDeviceDisconnected );
  //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP( EventDeviceDialog, CEDialog )
  //{{AFX_MSG_MAP( EventDeviceDialog )
  ON_BN_CLICKED( IDC_20_BUTTON_HELP, OnButtonHelp )
  ON_BN_CLICKED( IDC_20_CHECK_NAME, OnCheckNameFilter )
  //}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL EventDeviceDialog::OnInitDialog()
{
  CEDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow( this, gControls020 );

  OnCheckNameFilter();

  helpButton.SetIcon( IDI_ICON_HELP_SMALL );

  return TRUE;
}

void EventDeviceDialog::OnCancel()
{
  CEDialog::OnCancel();
}

void EventDeviceDialog::OnOK()
{
  UpdateData();

  if ( oldAlias != eventAlias && eventAlias.IsEmpty())
  {
    if ( deviceNameMask.IsEmpty() )
    {
      eventAlias = L"Device detector";
    }
    else
    {
      eventAlias = deviceNameMask;
    }
  }
  eventPtr->SetAlias( eventAlias );
  eventPtr->SetDescription( eventDescription );

  if ( checkNameMask )
  {
    eventPtr->SetDeviceName( deviceNameMask );
  }
  else
  {
    eventPtr->SetDeviceName( L"" );
  }

  // flags always set/reset no need to clear
  eventPtr->SetStateFilter( DEVICE_STATE::CONNECTED, checkDeviceConnected );
  eventPtr->SetStateFilter( DEVICE_STATE::DISCONNECTED, checkDeviceDisconnected );

  CEDialog::OnOK();
}

void EventDeviceDialog::OnCheckNameFilter()
{
  UpdateData();
  nameFilterControl.EnableWindow( checkNameMask );
}

void EventDeviceDialog::OnButtonHelp()
{
  ShellExecute( GetDesktopWindow()->m_hWnd, _T( "open" ), _T( "HH.EXE" ), _T( "ms-its:backuptime.chm::/html/event-time-editor.html" ), NULL, SW_SHOWDEFAULT );
}
