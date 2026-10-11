// Document modified at : Thursday, May 13, 2010 9:17:52 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEMailSlot.cpp: implementation of the CEMailSlot class.
#include "stdafx.h"

#include "CEMailSlot.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEMailSlot::CEMailSlot(LPCTSTR lp_strName) {
  m_hReceiver = INVALID_HANDLE_VALUE;
  if (lp_strName != NULL) {
    SetName(lp_strName);
  }
}

CEMailSlot::~CEMailSlot() {
  DestroyReceiver();
}

void CEMailSlot::SetName(LPCTSTR lp_strName) {
  m_csSlotName = lp_strName;
}

BOOL CEMailSlot::CreateReceiver() {
  BOOL l_boolResult = FALSE;
  if (!m_csSlotName.IsEmpty()) {
    CString l_csSlotName;
    l_csSlotName = _T("\\\\.\\mailslot\\") + m_csSlotName;
    m_hReceiver = CreateMailslot(l_csSlotName, 0, MAILSLOT_WAIT_FOREVER, (LPSECURITY_ATTRIBUTES)NULL);
    if (m_hReceiver != INVALID_HANDLE_VALUE) {
      l_boolResult = TRUE;
    }
  }
  return l_boolResult;
}

void CEMailSlot::DestroyReceiver() {
  if (m_hReceiver != INVALID_HANDLE_VALUE) {
    CloseHandle(m_hReceiver);
  }
}

BOOL CEMailSlot::Send(LPCTSTR lp_strRecepient, LPCTSTR lp_strText) {
  BOOL l_boolResult = FALSE;
  CEMailSlotMessage l_ceMessage;
  l_ceMessage.SetFrom(Core()->GetRunTimeSet()->m_csComputerName);
  l_ceMessage.SetTo(lp_strRecepient);
  l_ceMessage.SetMessage(lp_strText);
  if (l_ceMessage.TextToBuffer()) {
    l_boolResult = Send(&l_ceMessage, lp_strRecepient);
  }
  return l_boolResult;
}

BOOL CEMailSlot::Send(const LPMAILSLOTMESSAGE lp_ceMSMessage, LPCTSTR lp_strRecepient) {
  BOOL l_boolResult = FALSE;
  if (lp_ceMSMessage->GetBufferSize() > 0) {
    HANDLE l_hSlotFile = INVALID_HANDLE_VALUE;
    CString l_csSlotName;
    l_csSlotName.Format(_T("\\\\%s\\mailslot\\%s"), lp_strRecepient, m_csSlotName);
    DWORD l_dwordWritten;
    l_hSlotFile = CreateFile(
        l_csSlotName, GENERIC_WRITE, FILE_SHARE_READ, (LPSECURITY_ATTRIBUTES)NULL, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, (HANDLE)NULL);
    if (l_hSlotFile != INVALID_HANDLE_VALUE) {
      if (WriteFile(l_hSlotFile, lp_ceMSMessage->GetBuffer(), lp_ceMSMessage->GetBufferSize(), &l_dwordWritten, (LPOVERLAPPED)NULL)) {
        if (l_dwordWritten == lp_ceMSMessage->GetBufferSize()) {
          l_boolResult = TRUE;
        }
      }
      CloseHandle(l_hSlotFile);
    }
  }
  return l_boolResult;
}

BOOL CEMailSlot::Receive(const LPMAILSLOTMESSAGE lp_ceMSMessage) {
  BOOL l_boolResult = FALSE;
  DWORD l_dwordMessages = 0, l_dwordMessageSize = 0, l_dwordMaxSize = 512;
  if (GetMailslotInfo(m_hReceiver, &l_dwordMaxSize, &l_dwordMessageSize, &l_dwordMessages, (LPDWORD)NULL)) {
    if (l_dwordMessageSize != MAILSLOT_NO_MESSAGE) {
      lp_ceMSMessage->SetBufferSize(l_dwordMessageSize);
      if (ReadFile(m_hReceiver, lp_ceMSMessage->GetBuffer(), l_dwordMessageSize, &l_dwordMessages, NULL)) {
        if (l_dwordMessages == l_dwordMessageSize) {
          l_boolResult = lp_ceMSMessage->BufferToText();
        }
      }
    }
  }
  return l_boolResult;
}
