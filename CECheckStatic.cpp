// Document modified at : Wednesday, June 12, 2002 02:34:09 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CheckStatic.cpp : implementation file
#include "stdafx.h"

#include "CECheckStatic.h"

#include "resource.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

CECheckStatic::CECheckStatic() {
}

CECheckStatic::~CECheckStatic() {
}

BEGIN_MESSAGE_MAP(CECheckStatic, CStatic)
//{{AFX_MSG_MAP( CECheckStatic )
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL CECheckStatic::Init() {
  // Get the static size
  GetWindowRect(&rc_static_);
  ScreenToClient(&rc_static_);
  // Grab the caption off the static
  // We are going to put it on the button so it is aligned nicely
  CString caption;
  GetWindowText(caption);
  SetWindowText(NULL);
  // Now figure out how long the string is
  CDC* dc = this->GetDC();
  CSize size = dc->GetTextExtent(caption);
  // Add a bit for the button itself
  if (size.cy < 20) {
    size.cy = 20;
  }
  size.cx += 10;
  CRect checkbox(rc_static_.left, rc_static_.top, rc_static_.left + size.cx, rc_static_.top + size.cy);
  if (!check_box_.Create(caption, WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_CHECKBOX, checkbox, this, GetDlgCtrlID())) {
    return FALSE;
  }
  check_box_.SetFont(this->GetFont());
  check_box_.SetCheck(FALSE);
  // Build a list of dialog item ID's
  int control_id;
  CWnd* wnd = this;
  while (TRUE) {
    wnd = GetParent()->GetNextDlgTabItem(wnd, TRUE);
    control_id = ::GetDlgCtrlID(wnd->m_hWnd);
    for (size_t i = 0; i < control_ids_.size(); i++) {
      if (control_ids_[i] == control_id) {
        return TRUE;
      }
    }
    control_ids_.push_back(control_id);
  }
}

BOOL CECheckStatic::GetCheck() {
  return check_box_.GetCheck();
}

void CECheckStatic::AddItem(int control_id) {
  items_list_.push_back(control_id);
}

void CECheckStatic::ClearItems() {
  items_list_.clear();
}

BOOL CECheckStatic::OnCommand(WPARAM wParam, LPARAM lParam) {
  if (wParam == UINT(GetDlgCtrlID())) {
    SetCheck(!check_box_.GetCheck());
    return TRUE;
  }
  return CStatic::OnCommand(wParam, lParam);
}

void CECheckStatic::SetCheck(BOOL check) {
  check_box_.SetCheck(check);
  size_t array_size;
  size_t counter;
  CWnd* wnd;
  CRect rect;
  array_size = items_list_.size();
  if (array_size > 0) {
    for (counter = 0; counter < array_size; counter++) {
      GetParent()->GetDlgItem(items_list_[counter])->EnableWindow(check);
    }
  } else {
    array_size = control_ids_.size();
    for (counter = 0; counter < array_size; counter++) {
      wnd = GetParent()->GetDlgItem(control_ids_[counter]);
      // We grab the rect of the item, put it into client co-ord's and only modify items inside our static box
      wnd->GetWindowRect(&rect);
      ScreenToClient(&rect);
      if (rc_static_.PtInRect(rect.TopLeft()) && rc_static_.PtInRect(rect.BottomRight())) {
        wnd->EnableWindow(check);
      }
    }
  }
}
