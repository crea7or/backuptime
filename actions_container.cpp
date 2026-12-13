// Document modified at : Sunday, May 16, 2010 3:54:48 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"
#include "actions_container.h"
#include "schedule.h"
#include "job.h"
#include "logging.h"

namespace
{
  // File actions can touch the same paths through different schedules.
  std::timed_mutex fileActionsMutex;
  std::timed_mutex powerActionsMutex;
}

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

ActionsContainer::ActionsContainer()
{
  m_boolUserAccess = FALSE;
}

ActionsContainer::~ActionsContainer()
{}

ActionsContainer& ActionsContainer::operator=( const ActionsContainer& actionObjectsContainer )
{
  AbstractContainer::operator =( actionObjectsContainer );
  return *this;
}

ActionsContainer::ActionsContainer( const ActionsContainer &actionObjectsContainer )
{
  *this = actionObjectsContainer;
}

LPENTRY ActionsContainer::GetNew( const TYPE_ENTRY entryType )
{
  LPENTRY entryPtr = NULL;
  switch ( entryType )
  {
    case TYPE_ACTION_COPY:
      entryPtr = new ActionCopy;
      break;
    case TYPE_ACTION_SYNC:
      entryPtr = new ActionSync;
      break;
    case TYPE_ACTION_EXECUTE:
      entryPtr = new ActionExecute;
      break;
    case TYPE_ACTION_SHOWMESSAGE:
      entryPtr = new ActionShowMessage;
      break;
    case TYPE_ACTION_PLAYSOUND:
      entryPtr = new ActionPlaySound;
      break;
    case TYPE_ACTION_PAUSE:
      entryPtr = new ActionPause;
      break;
    case TYPE_ACTION_7ZIP:
      entryPtr = new Action7zip;
      break;
    case TYPE_ACTION_DELETE:
      entryPtr = new ActionDelete;
      break;
    case TYPE_ACTION_POWER:
      entryPtr = new ActionPower;
      break;
  }
  return entryPtr;
}

void ActionsContainer::AddListCtrlColumns( CEListCtrl* listCtrlPtr, const BOOL twoColumns )
{
  AbstractContainer::AddListCtrlColumns( listCtrlPtr, twoColumns );
  int l_intListCtrlSize;
  CRect l_mfcRect;
  listCtrlPtr->GetClientRect( l_mfcRect );
  if ( twoColumns )
  {
    l_intListCtrlSize = l_mfcRect.Width() / 3;
  }
  else
  {
    l_intListCtrlSize = l_mfcRect.Width() / 4;
  }
  CString l_csString;

  LVCOLUMN l_stColumn;
  l_stColumn.mask = LVCF_TEXT | LVCF_WIDTH;
  l_stColumn.cx = l_intListCtrlSize;
  Core()->GetLanguage()->GetString( 0x82, 0x00, &l_csString );
  l_stColumn.pszText = LPWSTR( LPCWSTR( l_csString ));
  listCtrlPtr->InsertColumn( 0, &l_stColumn );

  l_stColumn.cx = l_mfcRect.Width() - l_intListCtrlSize;
  Core()->GetLanguage()->GetString( 0x82, 0x01, &l_csString );
  l_stColumn.pszText = LPWSTR( LPCWSTR( l_csString ));
  listCtrlPtr->InsertColumn( 1, &l_stColumn );
}

void ActionsContainer::SetColumnsWidth( LPELISTCTRL listCtrlPtr, int l_intWidth )
{
  int l_intListCtrlSize;
  if ( m_boolTwoColumns )
  {
    l_intListCtrlSize = l_intWidth / 3;
  }
  else
  {
    l_intListCtrlSize = l_intWidth / 4;
  }

  listCtrlPtr->SetColumnWidth( 0, l_intListCtrlSize );
  listCtrlPtr->SetColumnWidth( 1, l_intWidth - l_intListCtrlSize );

}

void ActionsContainer::MoveUpAction( const LPELISTCTRL listCtrlPtr )
{
  LPENTRY entryPtr = GetEntryFromList( listCtrlPtr );
  if ( entryPtr != NULL )
  {
    if ( entries.MoveUp( entryPtr ) > 0 )
    {
      listCtrlPtr->CtrlMoveUpItem( entryPtr );
    }
  }
}

void ActionsContainer::StartActions( const Job* jobPtr )
{
  LPACTION actionPtr;
  CString l_csString, l_csTemp, l_csTempT;

  Core()->GetLanguage()->GetString( 0x00, 0x10, &l_csTemp );
  l_csString.Format( l_csTemp, jobPtr->GetScheduleName());
  Core()->GetMessages()->AddMessage( l_csString, MICON_INFO );

  CEMMtimer l_ceTimer;
  l_ceTimer.StartTimer();

  m_dwordScheduleTime = l_ceTimer.GetTime();

  actionPtr = dynamic_cast< LPACTION >( GetFirstEntry());
  TYPE_MESSAGE_ICON entryType = MICON_INFO;
  uint32_t errors = 0;
  while ( actionPtr != NULL && !jobPtr->IsStopRequested() )
  {
    const auto type = actionPtr->GetType();
    std::timed_mutex* actionMutex = NULL;
    switch ( type )
    {
      case TYPE_ACTION_COPY:
      case TYPE_ACTION_SYNC:
      case TYPE_ACTION_DELETE:
      case TYPE_ACTION_7ZIP:
        actionMutex = &fileActionsMutex;
        break;
      case TYPE_ACTION_POWER:
        actionMutex = &powerActionsMutex;
        break;
    }
    std::unique_lock<std::timed_mutex> actionLock;
    if ( actionMutex )
    {
      actionLock = std::unique_lock<std::timed_mutex>( *actionMutex, std::defer_lock );
      while ( !jobPtr->IsStopRequested() && !actionLock.try_lock_for( std::chrono::milliseconds( 50 ) ) )
      {}
      if ( jobPtr->IsStopRequested() )
      {
        break;
      }
    }
    jobPtr->SetCurrentAction( actionPtr->GetAlias() );
    m_dwordActionTime = l_ceTimer.GetTime();
    Logging::Info( L"Schedule: '%s' , Action: '%s' (%s) - started.", jobPtr->GetScheduleName(), actionPtr->GetAlias(), actionPtr->GetItemName());
    const BOOL succeeded = actionPtr->StartAction( jobPtr );
    if ( actionLock.owns_lock() )
    {
      actionLock.unlock();
    }
    jobPtr->SetCurrentAction( L"" );
    if ( jobPtr->IsStopRequested() )
    {
      break;
    }
    if ( succeeded )
    {
      entryType = MICON_DONE;
      Core()->GetLanguage()->GetString( 0x00, 0x14, &l_csTemp );
    }
    else
    {
      entryType = MICON_FAILED;
      errors++;
      Core()->GetLanguage()->GetString( 0x00, 0x15, &l_csTemp );
    }
    l_csString.Format( l_csTemp, jobPtr->GetScheduleName(), actionPtr->GetAlias());
    Core()->GetMessages()->AddMessage( l_csString, entryType );

    m_dwordActionTime = l_ceTimer.GetTime() - m_dwordActionTime;
    Core()->GetLanguage()->GetString( 0x00, 0x2B, &l_csTemp );
    CEHelper::MakeTimeSizeString( &l_csTempT, m_dwordActionTime );
    l_csString.Format( l_csTemp, jobPtr->GetScheduleName(), actionPtr->GetAlias(), l_csTempT.GetString());
    Core()->GetMessages()->AddMessage( l_csString, MICON_INFO );

    actionPtr = dynamic_cast< LPACTION >( GetNextEntry());
  };
  jobPtr->SetCurrentAction( L"" );

  m_dwordScheduleTime = l_ceTimer.GetTime() - m_dwordScheduleTime;

  Core()->GetLanguage()->GetString( 0x00, 0x2C, &l_csTemp );
  CEHelper::MakeTimeSizeString( &l_csTempT, m_dwordScheduleTime );
  l_csString.Format( l_csTemp, jobPtr->GetScheduleName(), l_csTempT.GetString());
  Core()->GetMessages()->AddMessage( l_csString, MICON_INFO );

  l_ceTimer.StopTimer();


  Core()->GetLanguage()->GetString( 0x00, 0x11, &l_csTemp );
  l_csString.Format( l_csTemp, jobPtr->GetScheduleName());
  if ( jobPtr->IsStopRequested() )
  {
    Logging::Info( L"Schedule: '%s' - stopped by user.", jobPtr->GetScheduleName() );
  }
  else if ( errors > 0 )
  {
    Core()->GetMessages()->AddMessage( l_csString, MICON_WARNING );
  }
  else
  {
    Core()->GetMessages()->AddMessage( l_csString, MICON_DONE );
  }
}
