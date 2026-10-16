// Document modified at : Sunday, January 12, 2003 01:55:24 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "abstract_container.h"
#include "event_device.h"
#include "event_system.h"
#include "event_time.h"

class EventsContainer : public AbstractContainer {
 public:

  EventsContainer();
  ~EventsContainer() override;

  BOOL Check(const EventData& event_data, EventResult& trigger_result, Event** matched = nullptr, CompactTime* previous = nullptr);

  void SetColumnsWidth(CEListCtrlPointer, int = 0) override;
  void AddListCtrlColumns(CEListCtrl* list_ctrl, const BOOL two_columns = TRUE) override;

  EntryPointer GetNew(const EntryType) override;
};

using EventsContainerPointer = EventsContainer*;
