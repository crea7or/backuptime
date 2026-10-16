// Document modified at : Tuesday, April 27, 2010 1:27:02 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include <atomic>
#include <memory>

#include "actions_container.h"
#include "event.h"

class Schedule;

class Job : public backup::engine::Cancellation {
 public:

  Job();
  ~Job();

  void StartActions();
  void Report(const backup::engine::Report& report) const;

  void RequestCancel() {
    cancelled_.store(true);
  }

  bool IsCancelled() const {
    return cancelled_.load();
  }

  void SetThreadClass(CWinThread* lp_mfcThread);
  CWinThread* GetThreadClass();
  LPCWSTR GetScheduleName() const;
  const ActionsContainer* GetActions() const;
  void SetActive(const BOOL l_boolActive);
  BOOL GetActive();

  void SetSchedule(Schedule* schedulePtr);

  EVENT_RESULT* GetEventResult();

 protected:

  EVENT_RESULT triggerResult;
  std::atomic<bool> active_;
  std::atomic<bool> cancelled_{false};
  std::unique_ptr<CWinThread> thread_;
  CString m_csName;
  ActionsContainer m_ceActionsContainer;
};

typedef Job* LPJOB;
