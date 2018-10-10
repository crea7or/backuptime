// Document modified at : Wednesday, March 25, 2009 12:33:10 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEMessagesContainer.h: interface for the CEMessagesContainer class.
#pragma once

#include "CEAbstractContainer.h"
#include "CEMessage.h"

class CEMessagesContainer : public CEAbstractContainer
{
public:
  CEMessagesContainer();
  virtual ~CEMessagesContainer();

  void AddMessage( LPCTSTR lp_strMessage, const TYPE_MESSAGE_ICON l_enType = MICON_INFO );
  void AddListCtrlColumns( CEListCtrl* lp_ceListCtrl, const BOOL l_boolTwoColumns = TRUE );
  virtual void SetColumnsWidth( LPELISTCTRL, int = 0 );
  virtual LPENTRY GetNew( const TYPE_ENTRY );

  CECriticalSection* GetCriticalSection()
  {
    return &m_ceCriticalSection;
  }


  void CleanUp( const LPELISTCTRL );
  void AutoAdd( const LPELISTCTRL lp_mfcList );


  BOOL CEMessagesContainer::IsUpdated()
  {
    return m_boolUpdated;
  }

  void CEMessagesContainer::ResetUpdated()
  {
    m_boolUpdated = FALSE;
  }


protected:

  BOOL m_boolUpdated;
  int m_intLastIndex;

  CECriticalSection m_ceCriticalSection;

};

typedef CEMessagesContainer* LPMESSAGESCONTAINER;