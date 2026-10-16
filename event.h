// Document modified at : Thursday, May 13, 2010 9:18:41 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include <string>
#include <vector>

#include "compact_time.h"
#include "entry.h"
#include "time_utils.h"

struct EventData {
  EventData() {
    type = TYPE_NULL;
    message = 0;
  }

  EntryType type;
  CompactTime time;

  UINT message;
  std::wstring message_data;
  std::wstring message_data_name;
};

struct EventResult {
  EventResult() {
    Reset();
  }

  void Reset() {
    type = TYPE_NULL;
    time = CompactTime();
    event_data.clear();
    event_name.clear();
  }

  std::wstring event_name;
  std::wstring event_data;
  EntryType type;
  CompactTime time;
};

class Event : public Entry {
 public:

  Event(EntryType entry_type = TYPE_NULL);
  ~Event() override;

  EntryPointer GetNewCopy() override = 0;
  BOOL GetListDispInfo(LVITEM* list_item) override;
  int GetImage() override = 0;

  // results is filled by event that triggered
  virtual BOOL Check(const EventData&, EventResult&) = 0;

  void SetLastActivationTime(const CompactTime& event_time);
  CompactTime GetLastActivationTime() const;

  bool Save(picojson::object& entry_object) override;
  bool Load(picojson::object& entry_object) override;

 protected:

  void FillResult(EventResult& trigger_result);
  CompactTime last_activation_time_;
};

using EventPointer = Event*;
