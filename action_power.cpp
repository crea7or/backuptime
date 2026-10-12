// Document modified at : Sunday, January 24, 2010 4:03:05 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "action_power.h"

#include <reason.h>

#include "action_power_dialog.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

ActionPower::ActionPower() : Action(TYPE_ACTION_POWER) {
  SetOperation(0);
  SetHibernate(FALSE);
  SetForce(FALSE);
}

ActionPower::~ActionPower() {
}

bool ActionPower::Save(picojson::object& entryObject) {
  if (!Action::Save(entryObject)) {
    return false;
  }

  entryObject["hibernate"] = picojson::value(m_boolHibernate ? true : false);
  entryObject["force"] = picojson::value(m_boolForce ? true : false);
  entryObject["operation"] = picojson::value((int64_t)m_uintOperation);

  return true;
}

bool ActionPower::Load(picojson::object& entryObject) {
  if (!Action::Load(entryObject)) {
    return false;
  }

  m_boolHibernate = (BOOL)picojson::getBool(entryObject, "hibernate", false);
  m_boolForce = (BOOL)picojson::getBool(entryObject, "force", false);
  m_uintOperation = (UINT)picojson::getInt64(entryObject, "operation", 0);

  return true;
}

LPENTRY ActionPower::GetNewCopy() {
  LPACTIONPOWER entryPtr = new ActionPower;
  *entryPtr = *this;
  return entryPtr;
}

BOOL ActionPower::StartAction(const Job*) {
  BOOL result = FALSE;

  if (GetOperation() > 2 || !PreparePowerAction()) {
    return FALSE;
  }

  if (IsHibernate()) {
    result = RequestHibernate(IsForce());
  } else {
    UINT l_uintFlag = EWX_SHUTDOWN;
    if (GetOperation() == 1) {
      l_uintFlag = EWX_REBOOT;
    } else if (GetOperation() == 2) {
      l_uintFlag = EWX_LOGOFF;
    }
    if (IsForce()) {
      l_uintFlag |= EWX_FORCE;
    }
    result = RequestExit(l_uintFlag, SHTDN_REASON_MAJOR_APPLICATION | SHTDN_REASON_MINOR_OTHER | SHTDN_REASON_FLAG_PLANNED);
  }
  if (!result) {
    Core()->GetRunTimeSet()->m_boolSilentForShutdown = FALSE;
  }
  return result;
}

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

BOOL ActionPower::Edit(DWORD) {
  BOOL result = FALSE;
  ActionPowerDialog l_mfcDialog(this);
  if (l_mfcDialog.DoModal() == IDOK) {
    result = TRUE;
  }
  return result;
}
