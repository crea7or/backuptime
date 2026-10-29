// Document modified at : Thursday, May 13, 2010 9:19:10 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"
#include "action_execute.h"
#include "action_execute_dialog.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

ActionExecute::ActionExecute() : Action( TYPE_ACTION_EXECUTE )
{}

ActionExecute::~ActionExecute()
{}

LPCWSTR ActionExecute::GetArguments()
{
  return m_csArguments.c_str();
}

void ActionExecute::SetArguments( LPCWSTR arguments )
{
  m_csArguments = arguments;
}

bool ActionExecute::Save( picojson::object& entryObject )
{
  Action::Save( entryObject );

  if ( m_csArguments.length() > 0 )
  {
    entryObject[ "arguments" ] = picojson::value( StringUtils::ToUtf8( m_csArguments ));
  }

  return true;
}

bool ActionExecute::Load( picojson::object& entryObject )
{
  Action::Load( entryObject );

  m_csArguments = picojson::getWstring( entryObject, "arguments", L"" ).c_str();

  return true;
}

LPENTRY ActionExecute::GetNewCopy()
{
  LPACTIONEXECUTE entryPtr = new ActionExecute;
  *entryPtr = *this;
  return entryPtr;
}

BOOL ActionExecute::StartAction( const Job* )
{
  // runs on a job thread: no error dialogs, a failure is reported through the result
  SHELLEXECUTEINFO execute = { sizeof( execute ) };
  execute.fMask = SEE_MASK_FLAG_NO_UI | SEE_MASK_NOASYNC;
  execute.lpVerb = _T( "open" );
  execute.lpFile = info;
  execute.lpParameters = m_csArguments.c_str();
  execute.nShow = SW_SHOWNORMAL;
  return ::ShellExecuteEx( &execute );
}

BOOL ActionExecute::Edit( DWORD )
{
  BOOL result = FALSE;
  ActionExecuteDialog l_mfcDialog( this );
  if ( l_mfcDialog.DoModal() == IDOK )
  {
    result = TRUE;
  }
  return result;
}
