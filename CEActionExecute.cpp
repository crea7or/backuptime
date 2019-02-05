// Document modified at : Thursday, May 13, 2010 9:19:10 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEActionExecute.cpp: implementation of the CEActionExecute class.
#include "stdafx.h"
#include "CEActionExecute.h"
#include "CEActionExecuteDlg.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEActionExecute::CEActionExecute() : Action( TYPE_ACTION_EXECUTE )
{}

CEActionExecute::~CEActionExecute()
{}

CEActionExecute::CEActionExecute( const CEActionExecute &actionObject ) // copy
{
  *this = actionObject;
}

CEActionExecute& CEActionExecute::operator=( const CEActionExecute & actionObject )
{
  Entry::operator =( actionObject );
  m_csArguments = actionObject.m_csArguments;
  return *this;
}

LPCTSTR CEActionExecute::GetArguments()
{
  return m_csArguments;
}

void CEActionExecute::SetArguments( LPCTSTR lp_strArguments )
{
  m_csArguments = lp_strArguments;
}


BOOL CEActionExecute::Serialize( CArchive* mfcArchivePtr )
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


bool CEActionExecute::Save( picojson::object& entryObject )
{
  Action::Save( entryObject );

  if ( m_csArguments.GetLength() > 0 )
  {
    entryObject[ "arguments" ] = picojson::value( picojson::value( StringUtils::ToUtf8( std::wstring( m_csArguments.operator LPCWSTR()))));
  }

  return true;
}

bool CEActionExecute::Load( picojson::object& entryObject )
{
  Action::Load( entryObject );

  m_csArguments = StringUtils::FromUtf8( picojson::getString( entryObject, "arguments", "" )).c_str();

  return true;
}

LPENTRY CEActionExecute::GetNewCopy()
{
  LPACTIONEXECUTE entryPtr = new CEActionExecute;
  *entryPtr = *this;
  return entryPtr;
}

BOOL CEActionExecute::StartAction()
{
  BOOL result = FALSE;
  ShellExecute( NULL, _T( "open" ), m_csInfo, m_csArguments, NULL, SW_SHOWNORMAL );
  result = TRUE;
  return result;
}


BOOL CEActionExecute::Edit( DWORD )
{
  BOOL result = FALSE;
  CEActionExecuteDlg l_mfcDialog( this );
  if ( l_mfcDialog.DoModal() == IDOK )
  {
    result = TRUE;
  }
  return result;
}
