// Document modified at : Wednesday, March 25, 2009 12:33:10 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "abstract_container.h"
#include "message.h"

class MessagesContainer : public AbstractContainer
{
public:
  MessagesContainer();
  virtual ~MessagesContainer();

  void AddMessage( LPCWSTR lp_strMessage, const TYPE_MESSAGE_ICON entryType = MICON_INFO );
  void AddListCtrlColumns( CEListCtrl* listCtrlPtr, const BOOL twoColumns = TRUE );
  virtual void SetColumnsWidth( LPELISTCTRL, int = 0 );
  virtual LPENTRY GetNew( const TYPE_ENTRY );

  // job threads add messages at any time
  virtual bool Save( picojson::object& entryObject, const LPSTR name );

  CECriticalSection* GetCriticalSection()
  {
    return &m_ceCriticalSection;
  }

  void CleanUp( const LPELISTCTRL );
  void AutoAdd( const LPELISTCTRL lp_mfcList );

  BOOL MessagesContainer::IsUpdated()
  {
    return m_boolUpdated;
  }

  void MessagesContainer::ResetUpdated()
  {
    m_boolUpdated = FALSE;
  }

protected:

  BOOL m_boolUpdated;
  int m_intLastIndex;
  CECriticalSection m_ceCriticalSection;

};

typedef MessagesContainer* LPMESSAGESCONTAINER;
