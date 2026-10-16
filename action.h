// Document modified at : Sunday, March 21, 2010 3:34:53 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "engine/interfaces.h"
#include "entry.h"
#include "folders_container.h"
#include "images.h"

class Job;

class Action : public Entry {
 public:

  Action(TYPE_ENTRY entryType = TYPE_NULL);
  virtual ~Action();

  virtual LPENTRY GetNewCopy() = 0;
  virtual BOOL StartAction(const Job*) = 0;
  void ReportNative(const backup::engine::Report& report);
  virtual BOOL GetListDispInfo(LVITEM* listItemPtr);

  virtual int GetImage();

  DWORD GetActionErrors() {
    return m_dwordActionErrors;
  }

  void ResetActionErrors() {
    m_dwordActionErrors = 0;
  }

  void AddActionError() {
    if (m_dwordActionErrors < 0xFFFFFFFF) {
      m_dwordActionErrors++;
    }
  }

 private:

  DWORD m_dwordActionErrors;
};

typedef Action* LPACTION;
