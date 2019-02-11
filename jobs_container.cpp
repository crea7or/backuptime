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
  criticalSection.Enter();
  l_intSize = jobsArray.GetSize();
  criticalSection.Exit();
  return l_intSize;
}

void JobsContainer::StartNew( const LPSCHEDULE schedulePtr )
{
  criticalSection.Enter();
  LPJOB jobPtr = new Job;
  //jobPtr->SetActions( lp_ceSchedule->GetActions());
  //jobPtr->SetName( lp_ceSchedule->GetAlias());
  jobPtr->SetSchedule( schedulePtr );
  // set active before thread creation
  jobPtr->SetActive( TRUE );
  jobPtr->SetThreadClass( AfxBeginThread( StartTheThread, LPVOID( jobPtr )));
  jobsArray.Add( jobPtr );
  criticalSection.Exit();
}

void JobsContainer::FreeMemory()
{
  criticalSection.Enter();
  LPJOB lp_ceWork;
  for ( int l_intIndex = 0; l_intIndex < jobsArray.GetSize(); l_intIndex++ )
  {
    lp_ceWork = jobsArray[ l_intIndex ];
    if ( !lp_ceWork->GetActive())
    {
      jobsArray.SelfRemoveAt( l_intIndex );
      l_intIndex--;
    }
  }
  jobsArray.FreeExtra();
  criticalSection.Exit();
}

UINT JobsContainer::StartTheThread( LPVOID lp_voidWork )
{
  LPJOB lp_ceWork = reinterpret_cast< LPJOB >( lp_voidWork );
  if ( lp_ceWork != NULL )
  {
    lp_ceWork->StartActions( );
  }
  lp_ceWork->SetActive( FALSE );
  return 0;
}
