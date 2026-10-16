#pragma once

#include <memory>
#include <vector>

class CEUpdaterService {
 public:

  CEUpdaterService();
  virtual ~CEUpdaterService();
  void CheckForUpdates();
  // Called only on the main UI thread. Workers never create or message windows.
  void Poll(CWnd* parent);
  void Shutdown();

 protected:

  bool StartWorker();
  bool WaitForStop(DWORD milliseconds) const;
  virtual void RunWorker();

 private:

  static UINT WorkerThread(LPVOID parameter);
  std::unique_ptr<CWinThread> worker_;
  HANDLE stop_event_;
  bool shutting_down_ = false;
  bool downloading_ = false;
  bool success_ = false;
  DWORD build_number_ = 0;
  DWORD current_build_ = 0;
  DWORD checked_build_ = 0;
  std::vector<BYTE> message_;
  CString build_string_;
  CString download_path_;
  CString update_path_;
  CEUpdaterService(const CEUpdaterService&) = delete;
  CEUpdaterService& operator=(const CEUpdaterService&) = delete;
};

using CEUpdaterServicePointer = CEUpdaterService*;
