// Document modified at : Thursday, May 13, 2010 9:18:55 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"
#include "action_pause.h"
#include "action_pause_dialog.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

ActionPause::ActionPause() : Action( TYPE_ACTION_PAUSE )
{
  m_dwordMilliseconds = 1;
}

ActionPause::~ActionPause()
{

}

ActionPause::ActionPause( const ActionPause &actionObject ) // copy
{
  *this = actionObject;
}

ActionPause& ActionPause::operator=( const ActionPause & actionObject )
{
  Entry::operator =( actionObject );
  m_dwordMilliseconds = actionObject.m_dwordMilliseconds;
  return *this;
}

DWORD ActionPause::GetPause()
{
  return m_dwordMilliseconds;
}

void ActionPause::SetPause( DWORD l_dwordMilliseconds )
{
  m_dwordMilliseconds = l_dwordMilliseconds;
}

BOOL ActionPause::Serialize( CArchive* mfcArchivePtr )
{
  BOOL result = TRUE;
  result = Entry::Serialize( mfcArchivePtr );
  if ( mfcArchivePtr->IsStoring())
  {
    *mfcArchivePtr << m_dwordMilliseconds;
  }
  else
  {
    *mfcArchivePtr >> m_dwordMilliseconds;
  }
  return result;
}

bool ActionPause::Save( picojson::object& entryObject )
{
  Action::Save( entryObject );

  entryObject[ "milliseconds" ] = picojson::value(( int64_t )m_dwordMilliseconds );

  return true;
}

bool ActionPause::Load( picojson::object& entryObject )
{
  Action::Load( entryObject );

  m_dwordMilliseconds = ( UINT )picojson::getInt64( entryObject, "milliseconds", 0 );

  return true;
}

LPENTRY ActionPause::GetNewCopy()
{
  LPACTIONPAUSE entryPtr = new ActionPause;
  *entryPtr = *this;
  return entryPtr;
}

BOOL ActionPause::StartAction()
{
  BOOL result = TRUE;
  Sleep( m_dwordMilliseconds );
  return result;
}

BOOL ActionPause::Edit( DWORD )
{
  BOOL result = FALSE;
  ActionPauseDialog l_mfcDialog( this );
  if ( l_mfcDialog.DoModal() == IDOK )
  {
    result = TRUE;
  }
  return result;
}
