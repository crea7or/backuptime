// Document modified at : Saturday, August 17, 2002 05:11:56 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEWorksContainer.cpp: implementation of the CEWorksContainer class.
#include "stdafx.h"
#include "CEWorksContainer.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEWorksContainer::CEWorksContainer()
{}

CEWorksContainer::~CEWorksContainer()
{}

int CEWorksContainer::GetSize()
{
  int l_intSize;
  m_ccCriticalSection.Enter();
  l_intSize = m_caWorks.GetSize();
  m_ccCriticalSection.Exit();
  return l_intSize;
}

void CEWorksContainer::StartNew( const LPSCHEDULE lp_ceSchedule )
{
  m_ccCriticalSection.Enter();
  LPWORK lp_ceNewWork = new CEWork;
  lp_ceNewWork->SetActions( lp_ceSchedule->GetActions());
  lp_ceNewWork->SetName( lp_ceSchedule->GetAlias());
  lp_ceNewWork->SetActive( TRUE );
  lp_ceNewWork->SetThreadClass( AfxBeginThread( StartTheThread, LPVOID( lp_ceNewWork )));
  m_caWorks.Add( lp_ceNewWork );
  m_ccCriticalSection.Exit();
}

void CEWorksContainer::FreeMemory()
{
  m_ccCriticalSection.Enter();
  LPWORK lp_ceWork;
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

UINT CEWorksContainer::StartTheThread( LPVOID lp_voidWork )
{
  LPWORK lp_ceWork = reinterpret_cast< LPWORK >( lp_voidWork );
  if ( lp_ceWork != NULL )
  {
    lp_ceWork->StartActions();
  }
  lp_ceWork->SetActive( FALSE );
  return 0;
}