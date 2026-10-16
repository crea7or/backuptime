// Document modified at : Sunday, March 21, 2010 5:10:43 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "abstract_container.h"
#include "action_7zip.h"
#include "action_copy.h"
#include "action_delete.h"
#include "action_execute.h"
#include "action_pause.h"
#include "action_play_sound.h"
#include "action_power.h"
#include "action_show_message.h"
#include "action_sync.h"

class Job;
class Schedule;

class ActionsContainer : public AbstractContainer {
 public:

  ActionsContainer();
  ~ActionsContainer() override;

  ActionsContainer& operator=(const ActionsContainer& action_objects_container);
  ActionsContainer(const ActionsContainer& action_objects_container);

  void MoveUpAction(const CEListCtrlPointer list_ctrl);

  void AddListCtrlColumns(CEListCtrl* list_ctrl, const BOOL two_columns = TRUE) override;
  void SetColumnsWidth(CEListCtrlPointer, int = 0) override;
  void StartActions(const Job* job);
  EntryPointer GetNew(const EntryType) override;

  DWORD schedule_time_;
  DWORD action_time_;
};

using ActionsContainerPointer = ActionsContainer*;
