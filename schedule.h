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

  LPENTRY GetNewCopy();

  BOOL GetListDispInfo( LVITEM* listItemPtr );
  virtual int GetImage();

  BOOL Edit( DWORD l_dwordValue = 0 );

  BOOL Check( const EVENT_DATA* dataPtr );

  void StartActions();

  LPACTIONSCONTAINER GetActions();
  LPEVENTSCONTAINER GetEvents();

  virtual BOOL Serialize( CArchive* mfcArchivePtr );
  virtual bool Save( picojson::object& entryObject );
  virtual bool Load( picojson::object& entryObject );

  BOOL IsDeleteAfterEvent()
  {
    return m_boolDeleteAfterEvent;
  };

  void SetDeleteAfterEvent( BOOL l_boolDeleteAfterEvent )
  {
    m_boolDeleteAfterEvent = l_boolDeleteAfterEvent;
  };

protected:

  EVENT_RESULT triggerResult;
  CTime m_mfcLastActivationTime;
  BOOL m_boolDeleteAfterEvent;
  DWORD m_dwordTicks;

  ActionsContainer m_ceActions;
  EventsContainer m_ceEvents;
};


typedef Schedule* LPSCHEDULE;
