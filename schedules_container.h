// Document modified at : Sunday, December 01, 2002 05:16:07 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include <functional>

#include "abstract_container.h"
#include "schedule.h"

class SchedulesContainer : public AbstractContainer {
 public:

  SchedulesContainer();
  virtual ~SchedulesContainer();

  BOOL Check(const EVENT_DATA& eventData, const std::function<void(Schedule*)>& before_delete = std::function<void(Schedule*)>());

  void AddListCtrlColumns(LPELISTCTRL listCtrlPtr, const BOOL twoColumns = TRUE);
  virtual void SetColumnsWidth(LPELISTCTRL, int = 0);
  virtual LPENTRY GetNew(const TYPE_ENTRY);

  BOOL IsActive(const LPELISTCTRL);
};

typedef SchedulesContainer* LPSCHEDULESCONTAINER;
