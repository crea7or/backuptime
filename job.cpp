// Document modified at : Tuesday, April 27, 2010 1:26:56 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"
#include "job.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

Job::Job()
{
  m_boolActive = FALSE;
  mp_mfcWinThread = NULL;
}

Job::~Job()
{}

void Job::SetActions( const LPACTIONSCONTAINER lp_ceActionsContainer )
{
  m_ceActionsContainer = *lp_ceActionsContainer;
}

LPACTIONSCONTAINER Job::GetActions()
{
  return &m_ceActionsContainer;
}

void Job::SetActive( const BOOL l_boolActive )
{
  m_boolActive = l_boolActive;
}

BOOL Job::GetActive()
{
  return m_boolActive;
}

void Job::SetName( LPCTSTR lp_strName )
{
  m_csName = lp_strName;
}

LPCTSTR Job::GetName()
{
  return m_csName;
}

void Job::StartActions()
{
  m_ceActionsContainer.StartActions( GetName());
}

void Job::SetThreadClass( CWinThread* lp_mfcThread )
{
  mp_mfcWinThread = lp_mfcThread;
}

CWinThread* Job::GetThreadClass()
{
  return mp_mfcWinThread;
}
