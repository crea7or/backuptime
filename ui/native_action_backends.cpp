#include "stdafx.h"

#include "../action_execute.h"
#include "../action_play_sound.h"
#include "../action_power.h"
#include "../action_show_message.h"

// Legacy interactive-session backends. Headless jobs require an explicit Runtime
// implementation instead; phase 6 adds the authenticated owner-session adapter.
BOOL ActionPower::PreparePowerAction() {
  if (!Core()->SaveSettings()) {
    return FALSE;
  }
  Core()->GetRunTimeSet()->m_boolSilentForShutdown = TRUE;
  return TRUE;
}

BOOL ActionPower::RequestExit(UINT flags, DWORD reason) {
  return ExitWindowsEx(flags, reason);
}

BOOL ActionPower::RequestHibernate(BOOL force) {
  CEGetFromDll library(L"POWRPROF.DLL");
  typedef BOOL(WINAPI * HibernateAllowed)();
  const HibernateAllowed allowed = reinterpret_cast<HibernateAllowed>(library.GetProcAddress("IsPwrHibernateAllowed"));
  if (!allowed || !allowed()) {
    return FALSE;
  }
  library.CloseDll();
  library.OpenDll(L"KERNEL32.DLL");
  typedef BOOL(WINAPI * PowerState)(BOOL, BOOL);
  const PowerState state = reinterpret_cast<PowerState>(library.GetProcAddress("SetSystemPowerState"));
  return state ? state(FALSE, force) : FALSE;
}

HINSTANCE ActionExecute::LaunchProcess() {
  return ShellExecute(nullptr, L"open", info, m_csArguments.c_str(), nullptr, SW_SHOWNORMAL);
}

BOOL ActionPlaySound::PlayFile(LPCWSTR path, DWORD flags) {
  return PlaySound(path, nullptr, flags);
}

void ActionShowMessage::RequestMainWindow() {
  CWnd* mfcWndPtr = AfxGetMainWnd();
  if (mfcWndPtr && ::IsWindow(mfcWndPtr->GetSafeHwnd()))
    PostMessage(mfcWndPtr->GetSafeHwnd(), MSG_SHOWWINDOW, 0, 0);
}

int ActionShowMessage::DisplayMessage(LPCWSTR text) {
  return AfxMessageBox(text);
}

void ActionPower::RestorePowerAction() {
  Core()->GetRunTimeSet()->m_boolSilentForShutdown = FALSE;
}
