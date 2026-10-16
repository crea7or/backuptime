// Document modified at : Thursday, May 13, 2010 9:15:22 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEMailSlotMessage.h: interface for the CEMailSlotMessage class.
#pragma once

class CEMailSlotMessage {
 public:

  CEMailSlotMessage();
  ~CEMailSlotMessage();

  LPCTSTR GetMessage();
  LPCTSTR GetFrom();
  LPCTSTR GetTo();
  LPBYTE GetBuffer();
  DWORD GetBufferSize();

  void SetMessage(LPCTSTR);
  void SetFrom(LPCTSTR);
  void SetTo(LPCTSTR);

  LPBYTE SetBufferSize(const DWORD l_dwordSize);

  BOOL TextToBuffer();
  BOOL BufferToText();

 protected:

  void AllocateBuffer(const DWORD l_dwordSize);
  void FreeBuffer();

  //	BOOL TextLineToBuffer( StringPointer lp_csString, LPBYTE lp_byteBuffrer, DWORD l_dwordBufferLength, DWORD& l_dwordNumber );
  BOOL TextLineToBuffer(LPSTR lp_strString, LPBYTE lp_byteBuffrer, DWORD l_dwordBufferLength, DWORD& l_dwordNumber);
  BOOL BufferToTextLine(StringPointer lp_csString, LPBYTE lp_byteBuffrer, DWORD l_dwordBufferLength, DWORD& l_dwordNumber);

  CString m_csMessage;
  CString m_csFrom;
  CString m_csTo;
  LPBYTE mp_byteBuffer;
  DWORD m_dwordBufferSize;
};

typedef CEMailSlotMessage* LPMAILSLOTMESSAGE;
