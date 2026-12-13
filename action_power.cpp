// Document modified at : Sunday, January 24, 2010 4:03:05 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"
#include "action_power.h"
#include "action_power_dialog.h"
#include "job.h"
#include "logging.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

ActionPower::ActionPower() : Action( TYPE_ACTION_POWER )
{
  SetOperation( 0 );
  SetHibernate( FALSE );
  SetForce( FALSE );
}

ActionPower::~ActionPower()
{}

bool ActionPower::Save( picojson::object& entryObject )
{
  Action::Save( entryObject );

  entryObject[ "hibernate" ] = picojson::value( m_boolHibernate ? true : false );
  entryObject[ "force" ] = picojson::value( m_boolForce ? true : false );
  entryObject[ "operation" ] = picojson::value(( int64_t )m_uintOperation );

  return true;
}

bool ActionPower::Load( picojson::object& entryObject )
{
  Action::Load( entryObject );

  m_boolHibernate = ( BOOL )picojson::getBool( entryObject, "hibernate", false );
  m_boolForce = ( BOOL )picojson::getBool( entryObject, "force", false );
  m_uintOperation = ( UINT )picojson::getInt64( entryObject, "operation", 0 );

  return true;
}

LPENTRY ActionPower::GetNewCopy()
{
  LPACTIONPOWER entryPtr = new ActionPower;
  *entryPtr = *this;
  return entryPtr;
}

BOOL ActionPower::StartAction( const Job* job )
{
  BOOL result = FALSE;

  if ( job && !job->PreparePowerAction() )
  {
    return FALSE;
  }

  Core()->GetRunTimeSet()->m_boolSilentForShutdown = TRUE;

  if ( IsHibernate())
  {
    CEGetFromDll l_ceDll( _T( "POWRPROF.DLL" ));
    BOOL( PASCAL *lp_fnIsPwrHibernateAllowed )( VOID );
    ( FARPROC& )lp_fnIsPwrHibernateAllowed = l_ceDll.GetProcAddress( "IsPwrHibernateAllowed" );
    if (( lp_fnIsPwrHibernateAllowed != NULL ) && ( lp_fnIsPwrHibernateAllowed() == TRUE ))
    {
      l_ceDll.CloseDll();
      l_ceDll.OpenDll( _T( "KERNEL32.DLL" ));
      BOOL( PASCAL *lp_fnSetSystemPowerState )( BOOL, BOOL );
      ( FARPROC& )lp_fnSetSystemPowerState = l_ceDll.GetProcAddress( "SetSystemPowerState" );
      if ( lp_fnSetSystemPowerState != NULL )
      {
        result = lp_fnSetSystemPowerState( FALSE, IsForce());
      }
    }
  }
  else
  {
    UINT l_uintFlag = EWX_SHUTDOWN;
    if ( GetOperation() == 1 )
    {
      l_uintFlag = EWX_REBOOT;
    }
    else if ( GetOperation() == 2 )
    {
      l_uintFlag = EWX_LOGOFF;
    }
    // EWX_FORCE belongs to the flags; the second argument is only the shutdown reason
    if ( IsForce())
    {
      l_uintFlag |= EWX_FORCE;
    }
    result = ExitWindowsEx( l_uintFlag, SHTDN_REASON_MAJOR_OTHER | SHTDN_REASON_MINOR_OTHER | SHTDN_REASON_FLAG_PLANNED );
  }
  if ( IsHibernate() || !result )
  {
    Core()->GetRunTimeSet()->m_boolSilentForShutdown = FALSE;
  }
  if ( !result )
  {
    Logging::Warning( L"Power action did not complete." );
  }
  return result;
}

BOOL ActionPower::Edit( DWORD )
{
  BOOL result = FALSE;
  ActionPowerDialog l_mfcDialog( this );
  if ( l_mfcDialog.DoModal() == IDOK )
  {
    result = TRUE;
  }
  return result;
}
