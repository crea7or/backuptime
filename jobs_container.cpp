// Document modified at : Saturday, August 17, 2002 05:11:56 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEWorksContainer.cpp: implementation of the CEWorksContainer class.
#include "stdafx.h"
#include "jobs_container.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

JobsContainer::JobsContainer()
{}

JobsContainer::~JobsContainer()
{}

int JobsContainer::GetSize()
{
  int l_intSize;
  m_ccCriticalSection.Enter();
  l_intSize = m_caWorks.GetSize();
  m_ccCriticalSection.Exit();
  return l_intSize;
}

void JobsContainer::StartNew( const LPSCHEDULE lp_ceSchedule )
{
  m_ccCriticalSection.Enter();
  LPJOB lp_ceNewWork = new Job;
  lp_ceNewWork->SetActions( lp_ceSchedule->GetActions());
  lp_ceNewWork->SetName( lp_ceSchedule->GetAlias());
  lp_ceNewWork->SetActive( TRUE );
  lp_ceNewWork->SetThreadClass( AfxBeginThread( StartTheThread, LPVOID( lp_ceNewWork )));
  m_caWorks.Add( lp_ceNewWork );
  m_ccCriticalSection.Exit();
}

void JobsContainer::FreeMemory()
{
  m_ccCriticalSection.Enter();
  LPJOB lp_ceWork;
  for ( int l_intIndex = 0; l_intIndex < m_caWorks.GetSize(); l_intIndex++ )
  {
    lp_ceWork = m_caWorks[ l_intIndex ];
    if ( !lp_ceWork->GetActive())
    {
      m_caWorks.SelfRemoveAt( l_intIndex );
      l_intIndex--;
    }
  }
  m_caWorks.FreeExtra();
  m_ccCriticalSection.Exit();
}

UINT JobsContainer::StartTheThread( LPVOID lp_voidWork )
{
  LPJOB lp_ceWork = reinterpret_cast< LPJOB >( lp_voidWork );
  if ( lp_ceWork != NULL )
  {
    lp_ceWork->StartActions();
  }
  lp_ceWork->SetActive( FALSE );
  return 0;
}
