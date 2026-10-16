// Document modified at : Wednesday, January 08, 2003 11:46:29 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action.h"

class ActionPower : public Action {
 public:

  ActionPower();
  ~ActionPower() override;

  EntryPointer GetNewCopy() override;

  BOOL StartAction(const Job*) override;
  BOOL Edit(DWORD) override;

  BOOL IsHibernate() {
    return hibernate_;
  };

  BOOL IsForce() {
    return force_;
  };

  UINT GetOperation() {
    return operation_;
  };

  void SetHibernate(BOOL hibernate) {
    hibernate_ = hibernate;
  };

  void SetForce(BOOL force) {
    force_ = force;
  };

  void SetOperation(UINT operation) {
    operation_ = operation;
  };

  bool Save(picojson::object& entry_object) override;
  bool Load(picojson::object& entry_object) override;

 protected:

  virtual BOOL PreparePowerAction();
  virtual void RestorePowerAction();
  virtual BOOL RequestExit(UINT flags, DWORD reason);
  virtual BOOL RequestHibernate(BOOL force);

  BOOL hibernate_;
  BOOL force_;
  UINT operation_;
};

using ActionPowerPointer = ActionPower*;
