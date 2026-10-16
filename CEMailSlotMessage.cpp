// Document modified at : Thursday, May 13, 2010 9:15:23 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEMailSlotMessage.cpp: implementation of the CEMailSlotMessage class.
#include "stdafx.h"

#include "CEMailSlotMessage.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEMailSlotMessage::CEMailSlotMessage() {
  mp_byteBuffer = NULL;
  m_dwordBufferSize = 0;
}

CEMailSlotMessage::~CEMailSlotMessage() {
  FreeBuffer();
}

void CEMailSlotMessage::AllocateBuffer(const DWORD l_dwordSize) {
  FreeBuffer();
  mp_byteBuffer = LPBYTE(malloc(l_dwordSize));
  m_dwordBufferSize = l_dwordSize;
}

void CEMailSlotMessage::FreeBuffer() {
  if (mp_byteBuffer != NULL) {
    free(mp_byteBuffer);
    m_dwordBufferSize = 0;
  }
}

LPBYTE CEMailSlotMessage::GetBuffer() {
  return mp_byteBuffer;
}

DWORD CEMailSlotMessage::GetBufferSize() {
  return m_dwordBufferSize;
}

LPCTSTR CEMailSlotMessage::GetMessage() {
  return m_csMessage;
}

LPCTSTR CEMailSlotMessage::GetFrom() {
  return m_csFrom;
}

LPCTSTR CEMailSlotMessage::GetTo() {
  return m_csTo;
}

void CEMailSlotMessage::SetMessage(LPCTSTR lp_strMessage) {
  m_csMessage = lp_strMessage;
}

void CEMailSlotMessage::SetFrom(LPCTSTR lp_strFrom) {
  m_csFrom = lp_strFrom;
}

void CEMailSlotMessage::SetTo(LPCTSTR lp_strTo) {
  m_csTo = lp_strTo;
}

LPBYTE CEMailSlotMessage::SetBufferSize(const DWORD l_dwordSize) {
  AllocateBuffer(l_dwordSize);
  return GetBuffer();
}

BOOL CEMailSlotMessage::TextToBuffer() {
  BOOL l_boolResult = FALSE;
  DWORD l_dwordBufferCounter = 0;

  m_dwordBufferSize = m_csFrom.GetLength() + m_csTo.GetLength() + m_csMessage.GetLength() + 3;
  SetBufferSize(m_dwordBufferSize);
  memset((void*)mp_byteBuffer, 0, m_dwordBufferSize);  // Clear buffer

  LPSTR lp_strASCIItext = CEHelper::UNICODEtoASCII(&m_csFrom, CP_OEMCP);
  if (lp_strASCIItext != NULL) {
    l_boolResult = TextLineToBuffer(lp_strASCIItext, mp_byteBuffer, m_dwordBufferSize, l_dwordBufferCounter);
    free(lp_strASCIItext);
  }

  lp_strASCIItext = CEHelper::UNICODEtoASCII(&m_csTo, CP_OEMCP);
  if (lp_strASCIItext != NULL && l_boolResult) {
    l_boolResult = TextLineToBuffer(lp_strASCIItext, mp_byteBuffer, m_dwordBufferSize, l_dwordBufferCounter);
    free(lp_strASCIItext);
  }

  CString l_csMsg = m_csMessage;
  if (m_csMessage.GetLength() > 390) {
    l_csMsg = m_csMessage.Left(390);
  }

  lp_strASCIItext = CEHelper::UNICODEtoASCII(&l_csMsg, CP_OEMCP);
  if (lp_strASCIItext != NULL && l_boolResult) {
    l_boolResult = TextLineToBuffer(lp_strASCIItext, mp_byteBuffer, m_dwordBufferSize, l_dwordBufferCounter);
    free(lp_strASCIItext);
  }

  return l_boolResult;
}

BOOL CEMailSlotMessage::BufferToText() {
  BOOL l_boolResult = FALSE;
  DWORD l_dwordBufferCounter = 0;
  if (BufferToTextLine(&m_csFrom, mp_byteBuffer, m_dwordBufferSize, l_dwordBufferCounter)) {
    if (BufferToTextLine(&m_csTo, mp_byteBuffer, m_dwordBufferSize, l_dwordBufferCounter)) {
      l_boolResult = BufferToTextLine(&m_csMessage, mp_byteBuffer, m_dwordBufferSize, l_dwordBufferCounter);
      //		    m_csFrom.OemToAnsi();
      //			m_csTo.OemToAnsi();
      //			m_csMessage.OemToAnsi();
    }
  }
  return l_boolResult;
}

/*
BOOL CEMailSlotMessage::TextLineToBuffer( StringPointer lp_csString, LPBYTE lp_byteBuffrer, DWORD l_dwordBufferLength, DWORD& l_dwordNumber
)
{
    DWORD l_dwordLocalNumber = l_dwordNumber;
    BYTE l_byteChar;
    for ( int l_intCounter = 0; l_intCounter < lp_csString->GetLength(); l_intCounter++ )
    {
        l_byteChar = lp_csString->GetAt( l_intCounter );
        if ( l_byteChar == 0 )
        {
            l_byteChar = 32;
        }
        lp_byteBuffrer[ l_dwordLocalNumber ] = l_byteChar;
        l_dwordLocalNumber++;
        if ( l_dwordBufferLength <= l_dwordLocalNumber )
        {
            return FALSE;
        }
    }
    lp_byteBuffrer[l_dwordLocalNumber] = 0;
    l_dwordLocalNumber++;
    l_dwordNumber = l_dwordLocalNumber;
    return TRUE;
}*/

BOOL CEMailSlotMessage::TextLineToBuffer(LPSTR lp_strString, LPBYTE lp_byteBuffrer, DWORD l_dwordBufferLength, DWORD& l_dwordNumber) {
  BOOL l_boolResult = TRUE;
  DWORD l_dwordLocalNumber = l_dwordNumber;
  BYTE l_byteChar;
  if (lp_strString != NULL) {
    int l_intSize = strlen(lp_strString);
    for (int l_intCounter = 0; l_intCounter < l_intSize; l_intCounter++) {
      l_byteChar = lp_strString[l_intCounter];
      if (l_byteChar == 0) {
        l_byteChar = 32;
      }
      lp_byteBuffrer[l_dwordLocalNumber] = l_byteChar;
      l_dwordLocalNumber++;
      if (l_dwordBufferLength <= l_dwordLocalNumber) {
        return FALSE;
      }
    }
    lp_byteBuffrer[l_dwordLocalNumber] = 0;
    l_dwordLocalNumber++;
    l_dwordNumber = l_dwordLocalNumber;
  } else {
    l_dwordNumber = 0;
    l_boolResult = FALSE;
  }
  return l_boolResult;
}

BOOL CEMailSlotMessage::BufferToTextLine(StringPointer lp_csString,
                                         LPBYTE lp_byteBuffrer,
                                         DWORD l_dwordBufferLength,
                                         DWORD& l_dwordNumber) {
  DWORD l_dwordStartSize = l_dwordNumber, l_dwordEndSize;
  BYTE l_byteChar;
  do {
    l_byteChar = lp_byteBuffrer[l_dwordNumber];
    l_dwordNumber++;
  } while ((l_byteChar != 0) && (l_dwordNumber < l_dwordBufferLength));
  l_dwordEndSize = l_dwordNumber - l_dwordStartSize;
  lp_csString->Empty();
  LPTSTR lp_strString = lp_csString->GetBufferSetLength(l_dwordEndSize);
  memcpy(lp_strString, lp_byteBuffrer + l_dwordStartSize, l_dwordEndSize);
  lp_csString->ReleaseBuffer();
  return TRUE;
}
