// Document modified at : Monday, March 22, 2010 2:54:07 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEAdvButton.cpp : implementation file
#include "stdafx.h"

#include "CEAdvButton.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

CEAdvButton::CEAdvButton() {
  SetInvert(FALSE);
  monitor_adv_buttons_inside_ = FALSE;
}

CEAdvButton::~CEAdvButton() {
}

BEGIN_MESSAGE_MAP(CEAdvButton, CButton)
//{{AFX_MSG_MAP(CEAdvButton)
ON_CONTROL_REFLECT_EX(BN_CLICKED, &CEAdvButton::OnClicked)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

void CEAdvButton::AddControlToList(const int control_id) {
  control_ids_.push_back(control_id);
}

void CEAdvButton::ClearList() {
  control_ids_.clear();
}

void CEAdvButton::SetCheck(const int check) {
  if (check == 0) {
    EnableList(FALSE);
  } else {
    EnableList(TRUE);
  }
  CButton::SetCheck(check);
}

/*void CEAdvButton::SetCheck( const BOOL l_boolCheck )
{
  EnableList( l_boolCheck );
  CButton::SetCheck( l_boolCheck ? 1 : 0 );
}*/

void CEAdvButton::EnableList(BOOL enable) {
  CWnd* mfc_wnd;
  CEAdvButton* adv_button;

  if (invert_) {
    if (enable) {
      enable = FALSE;
    } else {
      enable = TRUE;
    }
  }
  size_t size = control_ids_.size();
  for (size_t cnt = 0; cnt < size; cnt++) {
    mfc_wnd = GetParent()->GetDlgItem(control_ids_[cnt]);
    mfc_wnd->EnableWindow(enable);
    if (monitor_adv_buttons_inside_) {
      adv_button = dynamic_cast<CEAdvButton*>(mfc_wnd);
      if (adv_button != NULL) {
        if (enable) {
          adv_button->EnableList(adv_button->GetCheck());
        } else {
          adv_button->EnableList(FALSE);  //  hide
        }
      }
    }
  }
}

BOOL CEAdvButton::OnClicked() {
  SetCheck(GetCheck());
  return FALSE;
}
