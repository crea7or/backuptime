// Document modified at : Saturday, April 22, 2017 7:10:12 PM , by user : Pavel , from computer : CREA7OR
#pragma once

#include "actions_container.h"
#include "entry.h"
#include "events_container.h"
#include "images.h"

class Schedule : public Entry {
 public:

  Schedule();
  virtual ~Schedule();

  BOOL GetListDispInfo(LVITEM* listItemPtr);
  virtual int GetImage();
  LPENTRY GetNewCopy();
  BOOL Edit(DWORD l_dwordValue = 0);
  BOOL Check(const EVENT_DATA& eventData);

  BOOL StartActions();

  LPACTIONSCONTAINER GetActions();
  LPEVENTSCONTAINER GetEvents();

  BOOL IsDeleteAfterEvent() {
    return m_boolDeleteAfterEvent;
  };

  void SetDeleteAfterEvent(BOOL l_boolDeleteAfterEvent) {
    m_boolDeleteAfterEvent = l_boolDeleteAfterEvent;
  };

  EVENT_RESULT GetEventResult() const;

  virtual bool Save(picojson::object& entryObject);
  virtual bool Load(picojson::object& entryObject);

 protected:

  virtual BOOL SubmitJob();
  virtual INT_PTR RunEditor(Schedule* working_copy);

  EVENT_RESULT triggerResult;
  CompactTime lastActivationTime;
  BOOL m_boolDeleteAfterEvent;
  DWORD m_dwordTicks;

  ActionsContainer m_ceActions;
  EventsContainer m_ceEvents;
};

typedef Schedule* LPSCHEDULE;
