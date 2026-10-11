// Document modified at : Thursday, May 13, 2010 9:15:40 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEImages.h: interface for the CEImages class.
#pragma once

#define ICON_EVENTS 0
#define ICON_SCHEDULES 1
#define ICON_EVENT_TIME 2
#define ICON_EVENT_SYSTEM 3
#define ICON_SCHEDULE 4
#define ICON_ACTION 5
#define ICON_ACTIONS 6
#define ICON_MESSAGES 7
#define ICON_INFO 8
#define ICON_QUESTION 9
#define ICON_WARNING 10
#define ICON_ERROR 11
#define ICON_FOLDER 12
#define ICON_FOLDER_DYNAMIC 13
#define ICON_FOLDER_CUSTOM 14
#define ICON_FILTER 15
#define ICON_SCHEDULE_GRAY 16
#define ICON_EVENT_DEVICE 17
#define ICON_DONE 18
#define ICON_FAILED 19

class Images {
 public:

  Images();
  ~Images();

  CImageList* GetSmallImagesList();
  HICON GetIconMain() const;
  HICON GetIconTray(const BOOL l_boolOn = TRUE) const;

 protected:

  CImageList m_mfcSmallImageList;

  HICON m_hiMainIcon;
  HICON m_hiTrayOn;
  HICON m_hiTrayOff;

  HCURSOR m_hcHand;
};

typedef Images* LPIMAGES;
