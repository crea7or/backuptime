// Document modified at : Thursday, May 13, 2010 9:15:40 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEImages.cpp: implementation of the CEImages class.
#include "stdafx.h"

#include "images.h"

#include "resource.h"

Images::Images() {
  HICON icon;
  small_image_list_.Create(16, 16, ILC_COLOR32 | ILC_MASK, 24, 32);
  main_icon_ = AfxGetApp()->LoadIcon(IDR_MAINFRAME);

  icon = AfxGetApp()->LoadIcon(IDI_ICON_EVENTS);
  small_image_list_.Add(icon);  // 0
  icon = AfxGetApp()->LoadIcon(IDI_ICON_SCHEDULES);
  small_image_list_.Add(icon);  // 1
  icon = AfxGetApp()->LoadIcon(IDI_ICON_EVENT_TIME);
  small_image_list_.Add(icon);  // 2
  icon = AfxGetApp()->LoadIcon(IDI_ICON_EVENT_SYSTEM);
  small_image_list_.Add(icon);  // 3
  icon = AfxGetApp()->LoadIcon(IDI_ICON_SCHEDULE);
  small_image_list_.Add(icon);  // 4
  icon = AfxGetApp()->LoadIcon(IDI_ICON_ACTION);
  small_image_list_.Add(icon);  // 5
  icon = AfxGetApp()->LoadIcon(IDI_ICON_ACTIONS);
  small_image_list_.Add(icon);  // 6
  icon = AfxGetApp()->LoadIcon(IDI_ICON_MESSAGES);
  small_image_list_.Add(icon);  // 7
  icon = AfxGetApp()->LoadIcon(IDI_ICON_INFO);
  small_image_list_.Add(icon);  // 8
  icon = AfxGetApp()->LoadIcon(IDI_ICON_QUESTION);
  small_image_list_.Add(icon);  // 9
  icon = AfxGetApp()->LoadIcon(IDI_ICON_WARNING);
  small_image_list_.Add(icon);  // 10
  icon = AfxGetApp()->LoadIcon(IDI_ICON_ERROR);
  small_image_list_.Add(icon);  // 11
  icon = AfxGetApp()->LoadIcon(IDI_ICON_FOLDER);
  small_image_list_.Add(icon);  // 12
  icon = AfxGetApp()->LoadIcon(IDI_ICON_FOLDER_DYNAMIC);
  small_image_list_.Add(icon);  // 13
  icon = AfxGetApp()->LoadIcon(IDI_ICON_FOLDER_CUSTOM);
  small_image_list_.Add(icon);  // 14
  icon = AfxGetApp()->LoadIcon(IDI_ICON_FILTER);
  small_image_list_.Add(icon);  // 15
  icon = AfxGetApp()->LoadIcon(IDI_ICON_SCHEDULE_GRAY);
  small_image_list_.Add(icon);  // 16
  icon = AfxGetApp()->LoadIcon(IDI_ICON_EVENT_DEVICE);
  small_image_list_.Add(icon);  // 17
  icon = AfxGetApp()->LoadIcon(IDI_ICON_DONE);
  small_image_list_.Add(icon);  // 18
  icon = AfxGetApp()->LoadIcon(IDI_ICON_FAILED);
  small_image_list_.Add(icon);  // 19

  tray_on_ = HICON(LoadImage(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDI_ICON_TRAY_ON), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR));
  tray_off_ = HICON(LoadImage(AfxGetInstanceHandle(), MAKEINTRESOURCE(IDI_ICON_TRAY_OFF), IMAGE_ICON, 16, 16, LR_DEFAULTCOLOR));
}

Images::~Images() {
}

HICON Images::GetIconTray(const BOOL on) const {
  if (on) {
    return tray_on_;
  } else {
    return tray_off_;
  }
}

HICON Images::GetIconMain() const {
  return main_icon_;
}

CImageList* Images::GetSmallImagesList() {
  return &small_image_list_;
}
