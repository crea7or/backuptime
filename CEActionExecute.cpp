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

CEActionExecute::CEActionExecute() : CEAction( TYPE_ACTION_EXECUTE )
{}

CEActionExecute::~CEActionExecute()
{}

CEActionExecute::CEActionExecute( const CEActionExecute &actionObject ) // copy
{
  *this = actionObject;
}

CEActionExecute& CEActionExecute::operator=( const CEActionExecute & actionObject )
{
  CEEntry::operator =( actionObject );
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


BOOL CEActionExecute::Serialize( CArchive* lp_mfcArchive )
{
  BOOL l_boolResult = TRUE;
  l_boolResult = CEEntry::Serialize( lp_mfcArchive );
  if ( lp_mfcArchive->IsStoring())
  {
    *lp_mfcArchive << m_csArguments;
  }
  else
  {
    *lp_mfcArchive >> m_csArguments;
  }
  return l_boolResult;
}


bool CEActionExecute::Save( picojson::object& entryObject )
{
  CEAction::Save( entryObject );

  if ( m_csArguments.GetLength() > 0 )
  {
    entryObject[ "arguments" ] = picojson::value( picojson::value( StringUtils::ToUtf8( std::wstring( m_csArguments.operator LPCWSTR()))));
  }

  return true;
}

bool CEActionExecute::Load( picojson::object& entryObject )
{
  CEAction::Load( entryObject );

  m_csArguments = StringUtils::FromUtf8( picojson::getString( entryObject, "arguments", "" )).c_str();

  return true;
}

LPENTRY CEActionExecute::GetNewCopy()
{
  LPACTIONEXECUTE lp_ceEntry = new CEActionExecute;
  *lp_ceEntry = *this;
  return lp_ceEntry;
}

BOOL CEActionExecute::StartAction()
{
  BOOL l_boolResult = FALSE;
  ShellExecute( NULL, _T( "open" ), m_csInfo, m_csArguments, NULL, SW_SHOWNORMAL );
  l_boolResult = TRUE;
  return l_boolResult;
}


BOOL CEActionExecute::Edit( DWORD )
{
  BOOL l_boolResult = FALSE;
  CEActionExecuteDlg l_mfcDialog( this );
  if ( l_mfcDialog.DoModal() == IDOK )
  {
    l_boolResult = TRUE;
  }
  return l_boolResult;
}
