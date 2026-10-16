// Document modified at : Sunday, January 24, 2010 4:03:05 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "action_power.h"

#include <reason.h>

#include "job.h"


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

bool ActionPower::Save(picojson::object& entry_object) {
  if (!Action::Save(entry_object)) {
    return false;
  }

  entry_object["hibernate"] = picojson::value(hibernate_ ? true : false);
  entry_object["force"] = picojson::value(force_ ? true : false);
  entry_object["operation"] = picojson::value((int64_t)operation_);

  return true;
}

bool ActionPower::Load(picojson::object& entry_object) {
  if (!Action::Load(entry_object)) {
    return false;
  }

  hibernate_ = (BOOL)picojson::getBool(entry_object, "hibernate", false);
  force_ = (BOOL)picojson::getBool(entry_object, "force", false);
  operation_ = (UINT)picojson::getInt64(entry_object, "operation", 0);

  return true;
}

EntryPointer ActionPower::GetNewCopy() {
  ActionPowerPointer entry = new ActionPower;
  *entry = *this;
  return entry;
}

BOOL ActionPower::StartAction(const Job* job) {
  BOOL result = FALSE;

  if (GetOperation() > 2 || (job && job->IsCancelled()) || !PreparePowerAction()) {
    return FALSE;
  }
  if (job && job->IsCancelled()) {
    RestorePowerAction();
    return FALSE;
  }

  if (IsHibernate()) {
    result = RequestHibernate(IsForce());
  } else {
    UINT flag = EWX_SHUTDOWN;
    if (GetOperation() == 1) {
      flag = EWX_REBOOT;
    } else if (GetOperation() == 2) {
      flag = EWX_LOGOFF;
    }
    if (IsForce()) {
      flag |= EWX_FORCE;
    }
    result = RequestExit(flag, SHTDN_REASON_MAJOR_APPLICATION | SHTDN_REASON_MINOR_OTHER | SHTDN_REASON_FLAG_PLANNED);
  }
  if (!result) {
    RestorePowerAction();
  }
  return result;
}
