// Document modified at : Tuesday, April 27, 2010 1:26:56 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEWork.cpp: implementation of the CEWork class.
#include "stdafx.h"
#include "CEWork.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEWork::CEWork()
{
  m_boolActive = FALSE;
  mp_mfcWinThread = NULL;
}

CEWork::~CEWork()
{}

void CEWork::SetActions( const LPACTIONSCONTAINER lp_ceActionsContainer )
{
  m_ceActionsContainer = *lp_ceActionsContainer;
}

LPACTIONSCONTAINER CEWork::GetActions()
{
  return &m_ceActionsContainer;
}

void CEWork::SetActive( const BOOL l_boolActive )
{
  m_boolActive = l_boolActive;
}

BOOL CEWork::GetActive()
{
  return m_boolActive;
}

void CEWork::SetName( LPCTSTR lp_strName )
{
  m_csName = lp_strName;
}

LPCTSTR CEWork::GetName()
{
  return m_csName;
}

void CEWork::StartActions()
{
  m_ceActionsContainer.StartActions( GetName());
}

void CEWork::SetThreadClass( CWinThread* lp_mfcThread )
{
  mp_mfcWinThread = lp_mfcThread;
}

CWinThread* CEWork::GetThreadClass()
{
  return mp_mfcWinThread;
}