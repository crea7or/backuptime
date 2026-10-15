// Document modified at : Sunday, August 11, 2002 05:10:06 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEWorksContainer.h: interface for the CEWorksContainer class.
#pragma once

#include <memory>
#include <mutex>
#include <vector>

#include "job.h"

class JobsContainer {
 public:

  JobsContainer();
  virtual ~JobsContainer();

  BOOL StartNew(Schedule* schedule);
  void FreeMemory();
  int GetSize();
  void WaitForAll();
  void CancelAll();

  static size_t WorkerLimit() {
    return 4;
  }

 protected:

  virtual CWinThread* CreateWorker(Job* job);

  static UINT StartTheThread(LPVOID lp_voidWork);

  std::recursive_mutex mutex_;
  std::vector<std::unique_ptr<Job>> jobs_;
};

typedef JobsContainer* LPJOBSCONTAINER;
