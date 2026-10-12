// Document modified at : Sunday, January 12, 2003 01:55:24 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "abstract_container.h"
#include "event_device.h"
#include "event_system.h"
#include "event_time.h"

class EventsContainer : public AbstractContainer {
 public:

  EventsContainer();
  virtual ~EventsContainer();

  BOOL Check(const EVENT_DATA& eventData, EVENT_RESULT& triggerResult, Event** matched = nullptr, CompactTime* previous = nullptr);

  virtual void SetColumnsWidth(LPELISTCTRL, int = 0);
  void AddListCtrlColumns(CEListCtrl* listCtrlPtr, const BOOL twoColumns = TRUE);

  virtual LPENTRY GetNew(const TYPE_ENTRY);
};

typedef EventsContainer* LPEVENTSCONTAINER;
