// Document modified at : Tuesday, December 10, 2002 03:49:08 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEResizeDialog.cpp : implementation file
#include "stdafx.h"

#include "CEResizeDialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

CEResizeDialog::CEResizeDialog(UINT dialog_id, CWnd* parent_window) : CEDialog(dialog_id, parent_window) {
  window_settings_ = NULL;
  //{{AFX_DATA_INIT(CEResizeDialog)
  // NOTE: the ClassWizard will add member initialization here
  //}}AFX_DATA_INIT
}

void CEResizeDialog::DoDataExchange(CDataExchange* data_exchange) {
  CEDialog::DoDataExchange(data_exchange);
  //{{AFX_DATA_MAP(CEResizeDialog)
  // NOTE: the ClassWizard will add DDX and DDV calls here
  //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(CEResizeDialog, CEDialog)
//{{AFX_MSG_MAP(CEResizeDialog)
ON_WM_SIZE()
ON_WM_CLOSE()
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL CEResizeDialog::OnInitDialog() {
  CEDialog::OnInitDialog();

  GetWindowRect(main_window_rect_);
  min_height_ = main_window_rect_.Height();
  min_width_ = main_window_rect_.Width();

  if (window_settings_ != NULL) {
    if (window_settings_->valid > 0) {
      MoveWindow(window_settings_->x,
                 window_settings_->y,
                 std::max(min_width_, window_settings_->width),
                 std::max(min_height_, window_settings_->height),
                 FALSE);
    }
  }

  allow_resize_ = TRUE;
  ReCalculateLayout();

  return TRUE;
}

void CEResizeDialog::OnSize(UINT n_type, int cx, int cy) {
  CEDialog::OnSize(n_type, cx, cy);
  if ((n_type != SIZE_MINIMIZED) && (allow_resize_ == TRUE)) {
    if (cx != 0 && cy != 0) {
      ReCalculateLayout();
    }
  }
}

void CEResizeDialog::OnClose() {
  CEDialog::OnClose();
}

void CEResizeDialog::OnOK() {
  SetWindowRectangle();
  CEDialog::OnOK();
}

void CEResizeDialog::OnCancel() {
  SetWindowRectangle();
  CEDialog::OnCancel();
}

void CEResizeDialog::GetNewOffset(int& horizontal_offset, int& vertical_offset) {
  CRect rect_ctrl;
  rect_ctrl = main_window_rect_;
  SetWindowRectangle();

  CleanWnds();

  horizontal_offset = main_window_rect_.Width() - rect_ctrl.Width();
  vertical_offset = main_window_rect_.Height() - rect_ctrl.Height();
}

void CEResizeDialog::SetWindowRectangle() {
  GetWindowRect(main_window_rect_);
  if (IsOnScreen()) {
    if (window_settings_ != NULL) {
      window_settings_->valid = 1;
      window_settings_->x = main_window_rect_.left;
      window_settings_->width = main_window_rect_.Width();
      window_settings_->y = main_window_rect_.top;
      window_settings_->height = main_window_rect_.Height();
    }
  }
}

CWnd* CEResizeDialog::GetAddControl(UINT control_id, CRect* rect) {
  CWnd* mfc_wnd;
  mfc_wnd = GetDlgItem(control_id);
  mfc_wnd->GetWindowRect(*rect);
  ScreenToClient(*rect);
  wnds_.push_back(mfc_wnd);
  return mfc_wnd;
}

void CEResizeDialog::MoveSizeControl(UINT control_id, int horizontal_offset, int vertical_offset, int width_change, int height_change) {
  CRect rect;
  CWnd* mfc_wnd = GetAddControl(control_id, &rect);
  mfc_wnd->MoveWindow(
      rect.left + horizontal_offset, rect.top + vertical_offset, rect.Width() + width_change, rect.Height() + height_change);
}

void CEResizeDialog::InvalidateAllControls() {
  size_t size = wnds_.size();
  for (size_t index = 0; index < size; index++) {
    wnds_[index]->Invalidate();
  }
}

void CEResizeDialog::MoveSizeTop(UINT control_id, int vertical_offset) {
  MoveSizeControl(control_id, 0, vertical_offset, 0, 0);
}

void CEResizeDialog::MoveSizePos(UINT control_id, int horizontal_offset, int vertical_offset) {
  MoveSizeControl(control_id, horizontal_offset, vertical_offset, 0, 0);
}

void CEResizeDialog::MoveSizeWidth(UINT control_id, int width_change) {
  MoveSizeControl(control_id, 0, 0, width_change, 0);
}

void CEResizeDialog::MoveSizeSize(UINT control_id, int width_change, int height_change) {
  MoveSizeControl(control_id, 0, 0, width_change, height_change);
}

void CEResizeDialog::MoveSizeTopWidth(UINT control_id, int vertical_offset, int width_change) {
  MoveSizeControl(control_id, 0, vertical_offset, width_change, 0);
}

void CEResizeDialog::MoveSizeLeft(UINT control_id, int horizontal_offset) {
  MoveSizeControl(control_id, horizontal_offset, 0, 0, 0);
}
