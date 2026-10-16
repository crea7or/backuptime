// Document modified at : Thursday, December 05, 2002 04:56:17 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include <vector>

class CEResizeDialog : public CEDialog {
  // Construction

 public:

  CEResizeDialog(UINT dialog_id, CWnd* parent_window = NULL);  // standard constructor

  // Dialog Data
  //{{AFX_DATA(CEResizeDialog)
  //}}AFX_DATA

  virtual void ReCalculateLayout() = 0;

  // Overrides
  // ClassWizard generated virtual function overrides
  //{{AFX_VIRTUAL(CEResizeDialog)

 protected:

  void DoDataExchange(CDataExchange* data_exchange) override;  // DDX/DDV support
                                                               //}}AFX_VIRTUAL

  // Implementation

 protected:

  void SetWindowSettingsStructure(WindowPlacement* window_settings) {
    window_settings_ = window_settings;
  };

  WindowPlacement* window_settings_;

  void SetWindowRectangle();
  void GetNewOffset(int& horizontal_offset, int& vertical_offset);
  CWnd* GetAddControl(UINT control_id, CRect*);
  void MoveSizeControl(UINT control_id, int horizontal_offset, int vertical_offset, int width_change, int height_change);
  void MoveSizeWidth(UINT control_id, int width_change);
  void MoveSizeTop(UINT control_id, int vertical_offset);
  void MoveSizeLeft(UINT control_id, int horizontal_offset);
  void MoveSizeTopWidth(UINT control_id, int vertical_offset, int width_change);
  void MoveSizePos(UINT control_id, int horizontal_offset, int vertical_offset);
  void MoveSizeSize(UINT control_id, int horizontal_offset, int vertical_offset);

  void InvalidateAllControls();

  void CleanWnds() {
    wnds_.clear();
  };

  std::vector<CWnd*> wnds_;

  // Generated message map functions
  //{{AFX_MSG(CEResizeDialog)
  BOOL OnInitDialog() override;
  void OnOK() override;
  void OnCancel() override;
  afx_msg void OnSize(UINT n_type, int cx, int cy);
  afx_msg void OnClose();
  //}}AFX_MSG
  DECLARE_MESSAGE_MAP()
};
