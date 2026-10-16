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
  ~Job() override;

  void StartActions();
  void Report(const backup::engine::Report& report) const;

  void RequestCancel() {
    cancelled_.store(true);
  }

  bool IsCancelled() const override {
    return cancelled_.load();
  }

  void SetThreadClass(CWinThread* thread);
  CWinThread* GetThreadClass();
  LPCWSTR GetScheduleName() const;
  const ActionsContainer* GetActions() const;
  void SetActive(const BOOL active);
  BOOL GetActive();

  void SetSchedule(Schedule* schedule);

  EventResult* GetEventResult();

 protected:

  EventResult trigger_result_;
  std::atomic<bool> active_;
  std::atomic<bool> cancelled_{false};
  std::unique_ptr<CWinThread> thread_;
  CString name_;
  ActionsContainer actions_container_;
};

using JobPointer = Job*;
