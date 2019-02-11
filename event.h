// Document modified at : Thursday, May 13, 2010 9:18:41 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "entry.h"
#include "time_utils.h"
#include "compact_time.h"
#include <vector>
#include <string>

struct EVENT_DATA
{
  EVENT_DATA()
  {
    type = TYPE_NULL;
  }

  TYPE_ENTRY type;
  CompactTime time;
  UINT message;
  WPARAM wParam;
  LPARAM lParam;
};

struct EVENT_RESULT
{
  EVENT_RESULT()
  {
    Reset();
  }

  void Reset()
  {
    type = TYPE_NULL;
    time = CompactTime();
    arrayOfStrings.clear();
    eventName.clear();
  }

  std::wstring eventName;
  TYPE_ENTRY type;
  CompactTime time;
  std::vector< std::wstring > arrayOfStrings;
};

class Event : public Entry
{
public:
  Event( TYPE_ENTRY entryType = TYPE_NULL );
  virtual ~Event();

  LPENTRY GetNewCopy() = 0;
  BOOL GetListDispInfo( LVITEM* listItemPtr );
  virtual int GetImage() = 0;

  // results is filled by event that triggered
  virtual BOOL Check( const EVENT_DATA*, EVENT_RESULT& result ) = 0;

  void SetLastActivationTime( const CompactTime& eventTime );
  CompactTime GetLastActivationTime() const;

  virtual bool Save( picojson::object& entryObject );
  virtual bool Load( picojson::object& entryObject );

protected:

  void FillResult( EVENT_RESULT& triggerResult );
  CompactTime lastActivationTime;

};

typedef Event* LPEVENT;
