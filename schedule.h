// Document modified at : Saturday, April 22, 2017 7:10:12 PM , by user : Pavel , from computer : CREA7OR
#pragma once

#include "actions_container.h"
#include "entry.h"
#include "events_container.h"
#include "images.h"

class Schedule : public Entry {
 public:

  Schedule();
  ~Schedule() override;

  BOOL GetListDispInfo(LVITEM* list_item) override;
  int GetImage() override;
  EntryPointer GetNewCopy() override;
  BOOL Edit(DWORD value = 0) override;
  BOOL Check(const EventData& event_data);

  BOOL StartActions();

  ActionsContainerPointer GetActions();
  EventsContainerPointer GetEvents();

  BOOL IsDeleteAfterEvent() {
    return delete_after_event_;
  };

  void SetDeleteAfterEvent(BOOL delete_after_event) {
    delete_after_event_ = delete_after_event;
  };

  EventResult GetEventResult() const;

  bool Save(picojson::object& entry_object) override;
  bool Load(picojson::object& entry_object) override;

 protected:

  virtual BOOL SubmitJob();
  virtual INT_PTR RunEditor(Schedule* working_copy);

  EventResult trigger_result_;
  CompactTime last_activation_time_;
  BOOL delete_after_event_;
  DWORD ticks_;

  ActionsContainer actions_;
  EventsContainer events_;
};

using SchedulePointer = Schedule*;
