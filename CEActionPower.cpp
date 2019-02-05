// Document modified at : Sunday, January 24, 2010 4:03:05 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEActionPower.cpp: implementation of the CEActionPower class.
#include "stdafx.h"
#include "CEActionPower.h"
#include "CEActionPowerDlg.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEActionPower::CEActionPower() : Action( TYPE_ACTION_POWER )
{
  SetOperation( 0 );
  SetHibernate( FALSE );
  SetForce( FALSE );
}

CEActionPower::~CEActionPower()
{}

CEActionPower& CEActionPower::operator=( const CEActionPower & actionObject )
{
  Entry::operator =( actionObject );

  m_boolHibernate = actionObject.m_boolHibernate;
  m_boolForce = actionObject.m_boolForce;
  m_uintOperation = actionObject.m_uintOperation;

  return *this;
}

CEActionPower::CEActionPower( const CEActionPower &actionObject ) // copy
{
  *this = actionObject;
}

BOOL CEActionPower::Serialize( CArchive* mfcArchivePtr )
{
  BOOL result = TRUE;
  result = Entry::Serialize( mfcArchivePtr );
  if ( mfcArchivePtr->IsStoring())
  {
    *mfcArchivePtr << m_boolHibernate;
    *mfcArchivePtr << m_boolForce;
    *mfcArchivePtr << m_uintOperation;
  }
  else
  {
    *mfcArchivePtr >> m_boolHibernate;
    *mfcArchivePtr >> m_boolForce;
    *mfcArchivePtr >> m_uintOperation;
  }
  return result;
}

bool CEActionPower::Save( picojson::object& entryObject )
{
  Action::Save( entryObject );

  entryObject[ "hibernate" ] = picojson::value( m_boolHibernate ? true : false );
  entryObject[ "force" ] = picojson::value( m_boolForce ? true : false );
  entryObject[ "operation" ] = picojson::value(( int64_t )m_uintOperation );

  return true;
}

bool CEActionPower::Load( picojson::object& entryObject )
{
  Action::Load( entryObject );

  m_boolHibernate = ( BOOL )picojson::getBool( entryObject, "hibernate", false );
  m_boolForce = ( BOOL )picojson::getBool( entryObject, "force", false );
  m_uintOperation = ( UINT )picojson::getInt64( entryObject, "operation", 0 );

  return true;
}

LPENTRY CEActionPower::GetNewCopy()
{
  LPACTIONPOWER entryPtr = new CEActionPower;
  *entryPtr = *this;
  return entryPtr;
}

BOOL CEActionPower::StartAction()
{
  BOOL result = FALSE;

  Core()->SaveSettings();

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
    result = ExitWindowsEx( l_uintFlag, IsForce() ? EWX_FORCE : 0 );
  }
  if ( !result )
  {
    Core()->GetRunTimeSet()->m_boolSilentForShutdown = FALSE;
  }
  return result;
}

BOOL CEActionPower::Edit( DWORD )
{
  BOOL result = FALSE;
  CEActionPowerDlg l_mfcDialog( this );
  if ( l_mfcDialog.DoModal() == IDOK )
  {
    result = TRUE;
  }
  return result;
}
