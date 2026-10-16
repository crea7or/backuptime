// Document modified at : Sunday, March 21, 2010 3:34:53 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "engine/interfaces.h"
#include "entry.h"
#include "folders_container.h"
#include "images.h"

class Job;

class Action : public Entry {
 public:

  Action(EntryType entry_type = TYPE_NULL);
  ~Action() override;

  EntryPointer GetNewCopy() override = 0;
  virtual BOOL StartAction(const Job*) = 0;
  void ReportNative(const backup::engine::Report& report);
  BOOL GetListDispInfo(LVITEM* list_item) override;

  int GetImage() override;

  DWORD GetActionErrors() {
    return action_errors_;
  }

  void ResetActionErrors() {
    action_errors_ = 0;
  }

  void AddActionError() {
    if (action_errors_ < 0xFFFFFFFF) {
      action_errors_++;
    }
  }

 private:

  DWORD action_errors_;
};

using ActionPointer = Action*;
