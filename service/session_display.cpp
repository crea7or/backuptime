#include "stdafx.h"

#include <commctrl.h>
#include <mmsystem.h>

#include "../picojson_utils.h"
#include "owner_runtime.h"

namespace backup {
namespace service {
namespace {
struct DialogContext {
  const std::atomic_bool* cancelled;
  uint64_t deadline;
};

HRESULT CALLBACK DialogCallback(HWND window, UINT message, WPARAM, LPARAM, LONG_PTR data) {
  const auto* context = reinterpret_cast<DialogContext*>(data);
  if (message == TDN_TIMER && (context->cancelled->load() || GetTickCount64() >= context->deadline))
    SendMessageW(window, TDM_CLICK_BUTTON, IDCANCEL, 0);
  return S_OK;
}
}  // namespace

bool DisplaySessionAction(const domain::Definition& action, DWORD timeout, const std::atomic_bool& cancelled) {
  if (cancelled.load() || !timeout || timeout > 30000) {
    SetLastError(ERROR_CANCELLED);
    return false;
  }
  const auto info = engine::Text(action.fields(), "info");
  if (action.kind() == domain::Kind::sound) {
    std::wstring path;
    if (!file_ops::OrdinaryPath(info.c_str(), &path))
      return false;
    return PlaySoundW(path.c_str(), nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT) != FALSE;
  }
  if (action.kind() != domain::Kind::message) {
    SetLastError(ERROR_ACCESS_DENIED);
    return false;
  }
  DialogContext context{&cancelled, GetTickCount64() + timeout};
  TASKDIALOGCONFIG config = {};
  config.cbSize = sizeof(config);
  config.dwFlags = TDF_CALLBACK_TIMER | TDF_ALLOW_DIALOG_CANCELLATION | TDF_SIZE_TO_CONTENT;
  config.dwCommonButtons = TDCBF_OK_BUTTON | TDCBF_CANCEL_BUTTON;
  config.pszWindowTitle = L"BackUpTime";
  config.pszContent = info.c_str();
  config.pfCallback = DialogCallback;
  config.lpCallbackData = reinterpret_cast<LONG_PTR>(&context);
  int button = IDCANCEL;
  const HRESULT result = TaskDialogIndirect(&config, &button, nullptr, nullptr);
  if (FAILED(result)) {
    SetLastError(static_cast<DWORD>(result));
    return false;
  }
  if (button != IDOK || cancelled.load() || GetTickCount64() >= context.deadline) {
    SetLastError(ERROR_CANCELLED);
    return false;
  }
  return true;
}
}  // namespace service
}  // namespace backup
