// Document modified at : Sunday, December 01, 2002 04:25:06 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "action_dialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

ActionDialog::ActionDialog(ActionDialogFlags flags, ActionPointer action, UINT dialog_id, CWnd* parent_window /*=NULL*/)
    : CEResizeDialog(dialog_id, parent_window) {
  //{{AFX_DATA_INIT(ActionDialog)
  //}}AFX_DATA_INIT
  flags_ = flags;
  action_ = action;
  alias_ = action_->GetAlias();
  description_ = action_->GetDescription();
  info_ = action_->GetInfo();
}

void ActionDialog::DoDataExchange(CDataExchange* data_exchange) {
  CEResizeDialog::DoDataExchange(data_exchange);
  //{{AFX_DATA_MAP(ActionDialog)
  DDX_Text(data_exchange, IDC_EDIT_ALIAS, alias_);
  DDV_MaxChars(data_exchange, alias_, 32);
  DDX_Text(data_exchange, IDC_EDIT_DESCRIPTION, description_);
  DDV_MaxChars(data_exchange, description_, 256);
  if ((flags_ & DO_NOT_USE_INFO) == 0) {
    DDX_Text(data_exchange, IDC_EDIT_INFO, info_);
    DDV_MaxChars(data_exchange, info_, 256);
  }
  //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(ActionDialog, CEResizeDialog)
//{{AFX_MSG_MAP(ActionDialog)
// NOTE: the ClassWizard will add message map macros here
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL ActionDialog::CheckAndSaveAlias() {
  BOOL result = FALSE;
  if (!UpdateData())
    return FALSE;
  if (!alias_.IsEmpty()) {
    action_->SetAlias(alias_);
    action_->SetDescription(description_);
    action_->SetInfo(info_);
    result = TRUE;
  } else {
    Core()->GetLanguage()->Warning(LNG_MESSAGE_ALIAS_CANNOT_BE_EMPTY);
  }
  return result;
}
