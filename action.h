// Document modified at : Sunday, March 21, 2010 3:34:53 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEAction.h: interface for the CEAction class.
#pragma once

#include "CEImages.h"
#include "entry.h"
#include "CEFoldersContainer.h"

class Action : public Entry
{
public:
  Action( TYPE_ENTRY l_enType = TYPE_NULL );
  virtual ~Action();

  virtual LPENTRY GetNewCopy() = 0;
  virtual BOOL StartAction() = 0;
  virtual BOOL GetListDispInfo( LVITEM* lp_mfcListItem );

  virtual int GetImage()
  {
    return ICON_ACTION;
  }

  DWORD GetActionErrors()
  {
    return m_dwordActionErrors;
  }

  void ResetActionErrors()
  {
    m_dwordActionErrors = 0;
  }

  void AddActionError()
  {
    if ( m_dwordActionErrors < 0xFFFFFFFF )
    {
      m_dwordActionErrors++;
    }
  }

private:

  DWORD m_dwordActionErrors;

};

typedef Action* LPACTION;
