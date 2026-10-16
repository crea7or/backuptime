// Document modified at : Thursday, May 13, 2010 9:18:41 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "event.h"
#include "images.h"

class EventSystem : public Event {
 public:

  EventSystem();
  ~EventSystem() override;

  EntryPointer GetNewCopy() override;
  BOOL Check(const EventData&, EventResult&) override;

  BOOL Edit(DWORD = 0) override;

  BOOL GetListDispInfo(LVITEM* list_item) override;
  int GetImage() override;

  void SetEvent(const UINT);
  UINT GetEvent();

 protected:

  UINT event_;
};

using EventSystemPointer = EventSystem*;
