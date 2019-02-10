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

ActionExecute::ActionExecute( const ActionExecute &actionObject ) // copy
{
  *this = actionObject;
}

ActionExecute& ActionExecute::operator=( const ActionExecute & actionObject )
{
  Entry::operator =( actionObject );
  m_csArguments = actionObject.m_csArguments;
  return *this;
}

LPCTSTR ActionExecute::GetArguments()
{
  return m_csArguments;
}

void ActionExecute::SetArguments( LPCTSTR lp_strArguments )
{
  m_csArguments = lp_strArguments;
}


BOOL ActionExecute::Serialize( CArchive* mfcArchivePtr )
{
  BOOL result = TRUE;
  result = Entry::Serialize( mfcArchivePtr );
  if ( mfcArchivePtr->IsStoring())
  {
    *mfcArchivePtr << m_csArguments;
  }
  else
  {
    *mfcArchivePtr >> m_csArguments;
  }
  return result;
}


bool ActionExecute::Save( picojson::object& entryObject )
{
  Action::Save( entryObject );

  if ( m_csArguments.GetLength() > 0 )
  {
    entryObject[ "arguments" ] = picojson::value( picojson::value( StringUtils::ToUtf8( std::wstring( m_csArguments.operator LPCWSTR()))));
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

BOOL ActionExecute::StartAction()
{
  BOOL result = FALSE;
  ShellExecute( NULL, _T( "open" ), m_csInfo, m_csArguments, NULL, SW_SHOWNORMAL );
  result = TRUE;
  return result;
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
