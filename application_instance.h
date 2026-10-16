#pragma once

#include <windows.h>

// Holds the process-instance mutex through shutdown, including failed startup.
class ApplicationInstance {
 public:

  explicit ApplicationInstance(LPCWSTR name)
      : mutex_(CreateMutex(nullptr, TRUE, name)), owner_(mutex_ && GetLastError() != ERROR_ALREADY_EXISTS) {
  }

  ~ApplicationInstance() {
    if (owner_)
      ReleaseMutex(mutex_);
    if (mutex_)
      CloseHandle(mutex_);
  }

  ApplicationInstance(const ApplicationInstance&) = delete;
  ApplicationInstance& operator=(const ApplicationInstance&) = delete;

  bool IsOwner() const {
    return owner_;
  }

 private:

  HANDLE mutex_;
  bool owner_;
};
