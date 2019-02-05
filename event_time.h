// Document modified at : Thursday, May 13, 2010 9:13:51 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEEventTime.h: interface for the CEEventTime class.
#pragma once

#include "images.h"
#include "event.h"

// handle time events
class EventTime : public Event
{
public:
  EventTime();
  virtual ~EventTime();

  EventTime& operator=( const EventTime& l_ceTask );
  EventTime( const EventTime &l_ceTask );

  LPENTRY GetNewCopy();

  virtual BOOL GetListDispInfo( LVITEM* lp_mfcListItem );
  virtual int GetImage();

  virtual BOOL Check( const EVENT_DATA* dataPtr );
  virtual BOOL Check( const CTime* lp_mfcCheckTime );
  virtual BOOL Edit( DWORD = 0 );

  void SetActivationTime( const CTime* lp_cmTime );
  CTime* GetActivationTime();
  void SetLastActivationTime( const CTime* lp_cmTime );
  CTime* GetLastActivationTime();
  BOOL CompareTimes( const CTime*, const CTime* );
  BOOL CompareTimes( const COMPACT_TIME& timeSrc, const COMPACT_TIME& timeDstPtr ) const;

  BOOL GetPereodicityFilter();
  BOOL GetDaysOfWeekFilter();
  void SetPereodicityFilter( const BOOL );
  void SetDaysOfWeekFilter( const BOOL );

  BOOL GetFridayFilter();
  BOOL GetMondayFilter();
  BOOL GetSundayFilter();
  BOOL GetSaturdayFilter();
  BOOL GetThursdayFilter();
  BOOL GetTuesdayFilter();
  BOOL GetWednesdayFilter();

  void SetFridayFilter( const BOOL );
  void SetMondayFilter( const BOOL );
  void SetSundayFilter( const BOOL );
  void SetSaturdayFilter( const BOOL );
  void SetThursdayFilter( const BOOL );
  void SetTuesdayFilter( const BOOL );
  void SetWednesdayFilter( const BOOL );

  int GetPereodicitySelectionFilter();
  int GetDaysCountFilter();
  int GetHoursCountFilter();
  int GetMinutesCountFilter();

  void SetPereodicitySelectionFilter( const int );
  void SetDaysCountFilter( const int );
  void SetHoursCountFilter( const int );
  void SetMinutesCountFilter( const int );

  virtual BOOL Serialize( CArchive* mfcArchivePtr );
  virtual bool Save( picojson::object& entryObject );
  virtual bool Load( picojson::object& entryObject );

protected:

  BOOL EventTime::CheckForWeekDay( const uint32_t dayOfWeek );
  BOOL CheckForWeekDay( const CTime* lp_mfcCheckTime );
  BOOL GetPereodicitySpan( CTimeSpan* lp_mfcTimeSpan );

protected:

  COMPACT_TIME lastActivationTime;

  CTime m_mfcActivationTime;
  CTime m_mfcLastActivationTime;

  BOOL	m_boolDaysOfWeekFilter;
  BOOL	m_boolPereodicityFilter;

  BOOL	m_boolFriday;
  BOOL	m_boolMonday;
  BOOL	m_boolSunday;
  BOOL	m_boolSaturday;
  BOOL	m_boolThursday;
  BOOL	m_boolTuesday;
  BOOL	m_boolWednesday;

  int		m_intPereodicitySelection;
  int		m_intDaysCount;
  int		m_intHoursCount;
  int		m_intMinutesCount;

};

typedef EventTime* LPEVENTTIME;
