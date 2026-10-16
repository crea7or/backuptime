// Document modified at : Sunday, January 24, 2010 4:03:06 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "message_dialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


DWORD g_controls00_b[] = {LNG_MESSAGE_VIEW_MESSAGE_CREATION_TIME, IDC_0B_STATIC, LNG_COMMON_OK, IDOK, 0};

DWORD g_tool_tips00_b[] = {LNG_TOOLTIP_COMMON_HELP_BUTTON, IDC_0B_BUTTON_HELP, 0};

MessageDialog::MessageDialog(MessagePointer message_entry, CWnd* parent_window /*=NULL*/)
    : CEResizeDialog(MessageDialog::IDD, parent_window) {
  SetWindowSettingsStructure(&Core()->GetWindowsSet()->message_editor_);
  tool_tips_ = g_tool_tips00_b;
  //{{AFX_DATA_INIT(MessageDialog)
  // NOTE: the ClassWizard will add member initialization here
  //}}AFX_DATA_INIT
  message_ = message_entry;
}

void MessageDialog::DoDataExchange(CDataExchange* data_exchange) {
  CEResizeDialog::DoDataExchange(data_exchange);
  //{{AFX_DATA_MAP(MessageDialog)
  DDX_Control(data_exchange, IDC_0B_BUTTON_HELP, button_help0_b_);
  DDX_Control(data_exchange, IDC_0B_STATIC_TIME, static_time_);
  DDX_Control(data_exchange, IDC_0B_TEXT, static_text_);
  DDX_Control(data_exchange, IDC_0B_ICON, static_icon_);
  //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(MessageDialog, CEResizeDialog)
//{{AFX_MSG_MAP(MessageDialog)
ON_BN_CLICKED(IDC_0B_BUTTON_HELP, &MessageDialog::OnButtonHelp)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL MessageDialog::OnInitDialog() {
  CEResizeDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow(this, g_controls00_b);

  UINT icon_index;
  switch (message_->GetIcon()) {
    case MICON_QUESTION:
      icon_index = IDI_ICON_QUESTION_BIG;
      break;
    case MICON_WARNING:
      icon_index = IDI_ICON_WARNING_BIG;
      break;
    case MICON_ERROR:
      icon_index = IDI_ICON_ERROR_BIG;
      break;
    default:
      icon_index = IDI_ICON_INFO_BIG;
      break;
  };
  HICON hicon_icon = AfxGetApp()->LoadIcon(icon_index);
  static_icon_.SetIcon(hicon_icon);
  static_text_.SetWindowText(message_->GetDescription());
  static_time_.SetWindowText(message_->GetAlias());


  button_help0_b_.SetIcon(IDI_ICON_HELP_SMALL);

  return TRUE;
}

void MessageDialog::OnButtonHelp() {
  ShellExecute(GetDesktopWindow()->m_hWnd,
               _T( "open" ),
               _T( "HH.EXE" ),
               _T( "ms-its:backuptime.chm::/html/view-message.html" ),
               NULL,
               SW_SHOWDEFAULT);
}

void MessageDialog::ReCalculateLayout() {
  int horizontal_offset, vertical_offset;
  GetNewOffset(horizontal_offset, vertical_offset);

  MoveSizeTopWidth(IDC_0B_STATIC_SEPARATOR, vertical_offset, horizontal_offset);
  MoveSizeLeft(IDC_0B_BUTTON_HELP, horizontal_offset);
  MoveSizePos(IDOK, horizontal_offset, vertical_offset);
  MoveSizeSize(IDC_0B_TEXT, horizontal_offset, vertical_offset);

  InvalidateAllControls();
}
