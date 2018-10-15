// Document modified at : Thursday, May 13, 2010 9:18:55 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEActionPause.cpp: implementation of the CEActionPause class.
#include "stdafx.h"
#include "CEActionPause.h"
#include "CEActionPauseDlg.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEActionPause::CEActionPause() : CEAction( TYPE_ACTION_PAUSE )
{
  m_dwordMilliseconds = 1;
}

CEActionPause::~CEActionPause()
{

}

CEActionPause::CEActionPause( const CEActionPause &actionObject ) // copy
{
  *this = actionObject;
}

CEActionPause& CEActionPause::operator=( const CEActionPause & actionObject )
{
  CEEntry::operator =( actionObject );
  m_dwordMilliseconds = actionObject.m_dwordMilliseconds;
  return *this;
}

DWORD CEActionPause::GetPause()
{
  return m_dwordMilliseconds;
}

void CEActionPause::SetPause( DWORD l_dwordMilliseconds )
{
  m_dwordMilliseconds = l_dwordMilliseconds;
}

BOOL CEActionPause::Serialize( CArchive* lp_mfcArchive )
{
  BOOL l_boolResult = TRUE;
  l_boolResult = CEEntry::Serialize( lp_mfcArchive );
  if ( lp_mfcArchive->IsStoring())
  {
    *lp_mfcArchive << m_dwordMilliseconds;
  }
  else
  {
    *lp_mfcArchive >> m_dwordMilliseconds;
  }
  return l_boolResult;
}

bool CEActionPause::Save( picojson::object& entryObject )
{
  CEAction::Save( entryObject );

  entryObject[ "milliseconds" ] = picojson::value( ( int64_t )m_dwordMilliseconds );

  return true;
}

bool CEActionPause::Load( picojson::object& entryObject )
{
  CEAction::Load( entryObject );

  m_dwordMilliseconds = ( UINT )picojson::getInt64( entryObject, "milliseconds", 0 );

  return true;
}

LPENTRY CEActionPause::GetNewCopy()
{
  LPACTIONPAUSE lp_ceEntry = new CEActionPause;
  *lp_ceEntry = *this;
  return lp_ceEntry;
}

BOOL CEActionPause::StartAction()
{
  BOOL l_boolResult = TRUE;
  Sleep( m_dwordMilliseconds );
  return l_boolResult;
}

BOOL CEActionPause::Edit( DWORD )
{
  BOOL l_boolResult = FALSE;
  CEActionPauseDlg l_mfcDialog( this );
  if ( l_mfcDialog.DoModal() == IDOK )
  {
    l_boolResult = TRUE;
  }
  return l_boolResult;
}