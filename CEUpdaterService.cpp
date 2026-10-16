#include "stdafx.h"

#include "CEUpdaterService.h"

#include "CEHTTPReader.h"
#include "CEUpdaterDlg.h"

CEUpdaterService::CEUpdaterService() : stop_event_(CreateEvent(nullptr, TRUE, FALSE, nullptr)) {
}

CEUpdaterService::~CEUpdaterService() {
  Shutdown();
  if (stop_event_) {
    CloseHandle(stop_event_);
  }
}

bool CEUpdaterService::WaitForStop(DWORD milliseconds) const {
  return !stop_event_ || WaitForSingleObject(stop_event_, milliseconds) != WAIT_TIMEOUT;
}

bool CEUpdaterService::StartWorker() {
  if (shutting_down_ || worker_ || !stop_event_) {
    return false;
  }
  success_ = false;
  CWinThread* thread = AfxBeginThread(WorkerThread, this, THREAD_PRIORITY_NORMAL, 0, CREATE_SUSPENDED);
  if (!thread) {
    return false;
  }
  thread->m_bAutoDelete = FALSE;
  worker_.reset(thread);
  thread->ResumeThread();
  return true;
}

void CEUpdaterService::Shutdown() {
  shutting_down_ = true;
  if (stop_event_) {
    SetEvent(stop_event_);
  }
  if (worker_) {
    WaitForSingleObject(worker_->m_hThread, INFINITE);
    worker_.reset();
  }
}

void CEUpdaterService::CheckForUpdates() {
  const uint64_t now = static_cast<uint64_t>(CTime::GetCurrentTime().GetTime());
  const DWORD checked_time = Core()->GetSystemSet()->checked_time_;
  if (!shutting_down_ && !worker_ && Core()->GetInterfaceSet()->check_for_updates_ && now >= checked_time && now - checked_time > 604800) {
    current_build_ = Core()->GetSystemSet()->app_build_;
    checked_build_ = Core()->GetSystemSet()->checked_build_;
    downloading_ = false;
    if (StartWorker()) {
      Core()->GetSystemSet()->checked_time_ = static_cast<DWORD>(now);
    }
  }
}

UINT CEUpdaterService::WorkerThread(LPVOID parameter) {
  CEUpdaterService* service = static_cast<CEUpdaterService*>(parameter);
  const HRESULT com = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
  if (FAILED(com)) {
    return 0;
  }
  try {
    service->RunWorker();
  } catch (CException* error) {
    error->Delete();
    service->success_ = false;
  } catch (...) {
    service->success_ = false;
  }
  CoUninitialize();
  return 0;
}

void CEUpdaterService::RunWorker() {
  CEHTTPReader reader;
  reader.SetCancellation([this]() {
    return WaitForStop(0);
  });
  if (downloading_) {
    const DWORD size = reader.SaveInternetFileToDisk(BACKUPTIME_URL_SETUP_FILE, download_path_);
    success_ = size > 0 && !WaitForStop(0) && MoveFileEx(download_path_, update_path_, MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
    if (!success_) {
      DeleteFile(download_path_);
    }
    return;
  }
  if (WaitForStop(5000)) {
    return;
  }
  reader.AllocateBuffer(5);
  if (reader.GetInternetFileIntoMemory(BACKUPTIME_URL_BUILD_NUMBER) != 5 || !reader.LastReadSucceeded()) {
    return;
  }
  build_number_ = 0;
  for (DWORD i = 0; i < 5; ++i) {
    const BYTE digit = reader.GetBuffer()[i];
    if (digit < '0' || digit > '9') {
      return;
    }
    build_number_ = build_number_ * 10 + (digit - '0');
  }
  if (build_number_ <= current_build_ || build_number_ <= checked_build_) {
    return;
  }
  build_string_ = CEHelper::ASCIItoUNICODE(reinterpret_cast<LPCSTR>(reader.GetBuffer()));
  reader.AllocateBuffer(16384);
  const DWORD size = reader.GetInternetFileIntoMemory(BACKUPTIME_URL_INFO_FILE);
  if (!size || !reader.LastReadSucceeded() || WaitForStop(0)) {
    return;
  }
  message_.assign(reader.GetBuffer(), reader.GetBuffer() + size);
  success_ = true;
}

void CEUpdaterService::Poll(CWnd* parent) {
  if (shutting_down_ || !worker_ || WaitForSingleObject(worker_->m_hThread, 0) != WAIT_OBJECT_0) {
    return;
  }
  worker_.reset();
  if (!success_) {
    return;
  }
  success_ = false;
  if (downloading_) {
    if (Core()->GetLanguage()->Question(LOBYTE(LNG_QUESTION_UPDATE_HAS_BEEN_SUCCESSFULLY_DOWNLOADED_THE_INSTALLATION_FILE_HAS),
                                        update_path_)) {
      const int slash = update_path_.ReverseFind(L'\\');
      if (slash >= 0) {
        ShellExecute(parent->GetSafeHwnd(), L"explore", update_path_.Left(slash), nullptr, nullptr, SW_SHOW);
      }
    }
    return;
  }
  Core()->GetSystemSet()->checked_build_ = build_number_;
  CEUpdaterDlg dialog(parent);
  dialog.SetMessage(message_.data(), static_cast<DWORD>(message_.size()));
  if (dialog.DoModal() != IDOK || shutting_down_) {
    return;
  }
  update_path_ = Core()->GetSystemSet()->update_save_path_;
  CEHelper::CompleteSlash(&update_path_);
  update_path_ += L"backuptime-" + build_string_ + L".exe";
  download_path_ = update_path_ + L".download";
  downloading_ = true;
  StartWorker();
}
