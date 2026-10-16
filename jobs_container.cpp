#include "stdafx.h"

#include "jobs_container.h"

#include <algorithm>
#include <limits>
#include <stdexcept>

#include "ui/native_reporting.h"

JobsContainer::JobsContainer() {
}

JobsContainer::~JobsContainer() {
  WaitForAll();
}

int JobsContainer::GetSize() {
  std::lock_guard<std::recursive_mutex> lock(mutex_);
  return static_cast<int>(jobs_.size());
}

BOOL JobsContainer::StartNew(Schedule* schedule) {
  if (Core() && Core()->ClientOnly())
    return FALSE;
  if (Core())
    backup::ui::ConfigureNativeReports(Core()->GetSystemSet()->include_copied_files_in_log_ != FALSE);
  if (!schedule) {
    return FALSE;
  }
  std::lock_guard<std::recursive_mutex> lock(mutex_);
  const size_t active = static_cast<size_t>(std::count_if(jobs_.begin(), jobs_.end(), [](const std::unique_ptr<Job>& job) {
    return job->GetActive() != FALSE;
  }));
  // A rejected job was never accepted: its schedule/event retains retry ownership.
  if (active >= WorkerLimit()) {
    return FALSE;
  }
  if (jobs_.size() >= static_cast<size_t>(std::numeric_limits<int>::max())) {
    throw std::length_error("Too many active jobs");
  }
  std::unique_ptr<Job> job(new Job);
  job->SetSchedule(schedule);
  // Allocate before creating a suspended worker so failure cannot strand it.
  if (jobs_.size() == jobs_.capacity()) {
    jobs_.reserve(jobs_.size() + jobs_.size() / 2 + 1);
  }
  CWinThread* thread = CreateWorker(job.get());
  if (thread == nullptr) {
    Core()->GetMessages()->AddMessage(L"Cannot start backup worker", MICON_ERROR);
    return FALSE;
  }
  thread->m_bAutoDelete = FALSE;
  job->SetThreadClass(thread);
  job->SetActive(TRUE);
  jobs_.push_back(std::move(job));
  thread->ResumeThread();
  return TRUE;
}

CWinThread* JobsContainer::CreateWorker(Job* job) {
  return AfxBeginThread(StartTheThread, job, THREAD_PRIORITY_NORMAL, 0, CREATE_SUSPENDED);
}

void JobsContainer::FreeMemory() {
  backup::ui::DrainNativeReports(Core());
  std::lock_guard<std::recursive_mutex> lock(mutex_);
  jobs_.erase(std::remove_if(jobs_.begin(),
                             jobs_.end(),
                             [](const std::unique_ptr<Job>& job) {
                               return !job->GetActive();
                             }),
              jobs_.end());
  // Retain capacity for subsequent backup runs instead of shrinking every tick.
}

void JobsContainer::WaitForAll() {
  // Shutdown runs after the UI stops publishing jobs. Workers need no container
  // lock while completing actions and writing messages.
  for (const auto& job : jobs_) {
    CWinThread* thread = job->GetThreadClass();
    if (thread != nullptr) {
      WaitForSingleObject(thread->m_hThread, INFINITE);
    }
  }
  backup::ui::DrainNativeReports(Core());
}

void JobsContainer::CancelAll() {
  std::lock_guard<std::recursive_mutex> lock(mutex_);
  for (const auto& job : jobs_)
    job->RequestCancel();
}

UINT JobsContainer::StartTheThread(LPVOID parameter) {
  Job* job = static_cast<Job*>(parameter);
  if (job == nullptr) {
    return 0;
  }
  bool failed = false;
  try {
    job->StartActions();
  } catch (CException* error) {
    error->Delete();
    failed = true;
  } catch (...) {
    failed = true;
  }
  if (failed) {
    try {
      job->Report({backup::engine::EventCode::worker_failed});
    } catch (CException* error) {
      error->Delete();
    } catch (...) {
      // Completion must remain observable even if reporting fails.
    }
  }
  job->SetActive(FALSE);
  return 0;
}
