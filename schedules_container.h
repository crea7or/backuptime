// Document modified at : Sunday, December 01, 2002 05:16:07 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include <functional>

#include "abstract_container.h"
#include "schedule.h"

class SchedulesContainer : public AbstractContainer {
 public:

  SchedulesContainer();
  ~SchedulesContainer() override;

  BOOL Check(const EventData& event_data, const std::function<void(Schedule*)>& before_delete = std::function<void(Schedule*)>());

  void AddListCtrlColumns(CEListCtrlPointer list_ctrl, const BOOL two_columns = TRUE) override;
  void SetColumnsWidth(CEListCtrlPointer, int = 0) override;
  EntryPointer GetNew(const EntryType) override;

  BOOL IsActive(const CEListCtrlPointer);
};

using SchedulesContainerPointer = SchedulesContainer*;
