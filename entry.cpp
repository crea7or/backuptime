// Document modified at : Thursday, May 13, 2010 9:14:11 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEEntry.cpp: implementation of the CEEntry class.
#include "stdafx.h"
#include "entry.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

Entry::Entry( TYPE_ENTRY l_enType )
{
  m_boolReadOnly = FALSE;
  m_boolActive = FALSE;
  m_intListItem = -1;
  m_byteVersion = 0;
  m_enType = l_enType;
  SetInEdit( FALSE );
  Core()->GetLanguage()->GetString( 0x80, BYTE( m_enType ), &m_csItemName );
}

Entry::~Entry()
{}

BOOL Entry::CompareAlias( LPCTSTR lp_strAlias )
{
  BOOL l_boolResult = FALSE;
  if ( m_csAlias.CompareNoCase( lp_strAlias ) == 0 )
  {
    l_boolResult = TRUE;
  }
  return l_boolResult;
}

Entry& Entry::operator=( const Entry& l_ceListEntry )
{
  m_boolReadOnly = l_ceListEntry.m_boolReadOnly;
  m_boolActive = l_ceListEntry.m_boolActive;
  m_csInfo = l_ceListEntry.m_csInfo;
  m_csAlias = l_ceListEntry.m_csAlias;
  m_enType = l_ceListEntry.m_enType;
  m_csDescription = l_ceListEntry.m_csDescription;
  return *this;
}

BOOL Entry::Serialize( CArchive* lp_mfcArchive )
{
  BOOL l_boolResult = TRUE;
  if ( lp_mfcArchive->IsStoring() == FALSE )
  {
    *lp_mfcArchive >> m_byteVersion;
    *lp_mfcArchive >> m_boolReadOnly;
    *lp_mfcArchive >> m_boolActive;
    *lp_mfcArchive >> m_csAlias;
    *lp_mfcArchive >> m_csInfo;
    *lp_mfcArchive >> m_csDescription;
  }
  return l_boolResult;
}

bool Entry::Save( picojson::object& entryObject )
{
  return Save( entryObject, FIELD_ALL );
}

bool Entry::Save( picojson::object& entryObject, const ENTRY_FIELDS fileds )
{
  if (( fileds & FIELD_READONLY ) > 0 )
  {
    entryObject[ "read_only" ] = picojson::value( m_boolReadOnly ? true : false );
  }
  if (( fileds & FIELD_ACTIVE ) > 0 )
  {
    entryObject[ "active" ] = picojson::value( m_boolActive ? true : false );
  }
  if ( m_csAlias.GetLength() > 0 && ( fileds & FIELD_ALIAS ) > 0 )
  {
    entryObject[ "alias" ] = picojson::value( picojson::value( StringUtils::ToUtf8( std::wstring( m_csAlias.operator LPCWSTR()))));
  }
  if ( m_csInfo.GetLength() > 0 && ( fileds & FIELD_INFO ) > 0 )
  {
    entryObject[ "info" ] = picojson::value( picojson::value( StringUtils::ToUtf8( std::wstring( m_csInfo.operator LPCWSTR()))));
  }
  if ( m_csDescription.GetLength() > 0 && ( fileds & FIELD_DESCRIPTION ) > 0 )
  {
    entryObject[ "description" ] = picojson::value( picojson::value( StringUtils::ToUtf8( std::wstring( m_csDescription.operator LPCWSTR()))));
  }
  return true;
}

bool Entry::Load( picojson::object& entryObject )
{
  m_boolReadOnly = picojson::getBool( entryObject, "read_only", false );
  m_boolActive = picojson::getBool( entryObject, "active", false );
  m_csAlias = StringUtils::FromUtf8( picojson::getString( entryObject, "alias", "" )).c_str();
  m_csInfo = StringUtils::FromUtf8( picojson::getString( entryObject, "info", "" )).c_str();
  m_csDescription = StringUtils::FromUtf8( picojson::getString( entryObject, "description", "" )).c_str();
  return true;
}

void Entry::SetActive( const BOOL l_boolActive )
{
  m_boolActive = l_boolActive;
}

BOOL Entry::IsActive()
{
  return m_boolActive;
}

void Entry::SetReadOnly( const BOOL l_boolReadOnly )
{
  m_boolReadOnly = l_boolReadOnly;
}

void Entry::SetListItem( const int l_intListItem )
{
  m_intListItem = l_intListItem;
}

Entry::Entry( const Entry &l_ceListEntry ) // copy
{
  *this = l_ceListEntry;
}

int Entry::GetListItem()
{
  return m_intListItem;
}

LPCTSTR Entry::GetAlias()
{
  return m_csAlias;
}

LPCTSTR Entry::GetItemName()
{
  return m_csItemName;
}

void Entry::SetAlias( LPCTSTR lp_strNewTaskAlias )
{
  m_csAlias = lp_strNewTaskAlias;
}

LPCTSTR Entry::GetDescription()
{
  return m_csDescription;
}

void Entry::SetDescription( LPCTSTR lp_strNewDescription )
{
  m_csDescription = lp_strNewDescription;
}

LPCTSTR Entry::GetInfo()
{
  return m_csInfo;
}

void Entry::SetInfo( LPCTSTR lp_strInfo )
{
  m_csInfo = lp_strInfo;
}

TYPE_ENTRY Entry::GetType()
{
  return m_enType;
}

BOOL Entry::IsReadOnly()
{
  return m_boolReadOnly;
}

BOOL Entry::IsValid( Entry* lp_ceEntry )
{
  BOOL l_boolResult = FALSE;
  if ( dynamic_cast< LPENTRY >( lp_ceEntry ) != NULL )
  {
    l_boolResult = TRUE;
  }
  return l_boolResult;
}
