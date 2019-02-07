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
  0
};

DWORD gToolTips020[] =
{
  0xA000, IDC_20_BUTTON_HELP,
  0
};

EventDeviceDialog::EventDeviceDialog( LPEVENTDEVICE eventPtr, CWnd* pParent ) : CEDialog( EventDeviceDialog::IDD, pParent )
{
  mp_dwordToolTips = gToolTips020;
  eventPtr = eventPtr;
  //{{AFX_DATA_INIT( EventDeviceDialog )
  //}}AFX_DATA_INIT
  eventAlias = eventPtr->GetAlias();
  oldAlias = eventAlias;
  deviceNameMask = eventPtr->GetDeviceName();
}

void EventDeviceDialog::DoDataExchange( CDataExchange* pDX )
{
  CEDialog::DoDataExchange( pDX );
  //{{AFX_DATA_MAP( EventDeviceDialog )
  DDX_Control( pDX, IDC_20_BUTTON_HELP, helpButton );
  DDX_Control( pDX, IDC_20_CHECK_NAME, deviceNameFilterCheck );
  DDX_Control( pDX, IDC_20_CHECK_CONNECTED, deviceConnectedCheck );
  DDX_Control( pDX, IDC_20_CHECK_DISCONNECTED, deviceDisconnectedCheck );
  DDX_Control( pDX, IDC_20_EDIT_NAME, nameFilterControl );
  DDX_Text( pDX, IDC_20_EDIT_NAME, deviceNameMask );
  DDX_Text( pDX, IDC_EDIT_ALIAS, eventAlias );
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

  deviceNameFilterCheck.SetCheck( !deviceNameMask.IsEmpty());
  deviceConnectedCheck.SetCheck( eventPtr->GetStateFilter( DEVICE_STATE::CONNECTED ));
  deviceDisconnectedCheck.SetCheck( eventPtr->GetStateFilter( DEVICE_STATE::DISCONNECTED ));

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

  if ( eventAlias.IsEmpty())
  {
    if ( deviceNameMask.IsEmpty() )
    {
      eventAlias = "Device detector";
    }
    else
    {
      eventAlias = deviceNameMask;
    }
  }
  eventPtr->SetAlias( eventAlias );

  if ( deviceNameFilterCheck.GetCheck() )
  {
    eventPtr->SetDeviceName( deviceNameMask );
  }
  else
  {
    eventPtr->SetDeviceName( "" );
  }

  //mp_ceEvent->SetStates( DEVICE_STATE::NO_STATE );
  eventPtr->SetStateFilter( DEVICE_STATE::CONNECTED, deviceConnectedCheck.GetCheck());
  eventPtr->SetStateFilter( DEVICE_STATE::DISCONNECTED, deviceDisconnectedCheck.GetCheck());

  CEDialog::OnOK();
}

void EventDeviceDialog::OnCheckNameFilter()
{
  UpdateData();
  nameFilterControl.EnableWindow( deviceNameFilterCheck.GetCheck() );
}

void EventDeviceDialog::OnButtonHelp()
{
  ShellExecute( GetDesktopWindow()->m_hWnd, _T( "open" ), _T( "HH.EXE" ), _T( "ms-its:backuptime.chm::/html/event-time-editor.html" ), NULL, SW_SHOWDEFAULT );
}
