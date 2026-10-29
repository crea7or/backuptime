// Document modified at : Saturday, April 22, 2017 7:10:12 PM , by user : Pavel , from computer : CREA7OR
#pragma once

#include "images.h"
#include "entry.h"
#include "actions_container.h"
#include "events_container.h"

class Schedule : public Entry
{
public:
  Schedule();
  virtual ~Schedule();

  BOOL GetListDispInfo( LVITEM* listItemPtr );
  virtual int GetImage();
  LPENTRY GetNewCopy();
  BOOL Edit( DWORD l_dwordValue = 0 );
  // TRUE when one of the events matches; the result is kept for Activate
  BOOL Check( const EVENT_DATA& eventData );
  // Records an activation; FALSE for an inactive schedule, which must not run
  BOOL Activate( const EVENT_RESULT& trigger );

  LPACTIONSCONTAINER GetActions();
  LPEVENTSCONTAINER GetEvents();

  BOOL IsDeleteAfterEvent()
  {
    return m_boolDeleteAfterEvent;
  };

  void SetDeleteAfterEvent( BOOL l_boolDeleteAfterEvent )
  {
    m_boolDeleteAfterEvent = l_boolDeleteAfterEvent;
  };

  EVENT_RESULT GetEventResult() const;

  virtual bool Save( picojson::object& entryObject );
  virtual bool Load( picojson::object& entryObject );

protected:

  EVENT_RESULT triggerResult;
  CompactTime lastActivationTime;
  BOOL m_boolDeleteAfterEvent;
  DWORD m_dwordTicks;

  ActionsContainer m_ceActions;
  EventsContainer m_ceEvents;
};


typedef Schedule* LPSCHEDULE;
