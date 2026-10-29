// Document modified at : Thursday, May 13, 2010 9:14:11 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEEntry.cpp: implementation of the CEEntry class.
#include "stdafx.h"
#include "entry.h"

#include <atomic>

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

namespace
{
std::atomic<uint64_t> lastRuntimeId( 0 );
}

Entry::Entry( TYPE_ENTRY entryType )
{
  runtimeId = ++lastRuntimeId;
  readOnly = FALSE;
  active = FALSE;
  listItemIndex = -1;
  type = entryType;
  Core()->GetLanguage()->GetString( 0x80, BYTE( type ), &itemName );
}

Entry::~Entry()
{}

BOOL Entry::CompareAlias( LPCWSTR lp_strAlias )
{
  return alias.CompareNoCase( lp_strAlias ) == 0 ? TRUE : FALSE;
}

Entry& Entry::operator=( const Entry& l_ceListEntry )
{
  readOnly = l_ceListEntry.readOnly;
  active = l_ceListEntry.active;
  info = l_ceListEntry.info;
  alias = l_ceListEntry.alias;
  type = l_ceListEntry.type;
  description = l_ceListEntry.description;
  return *this;
}

bool Entry::Save( picojson::object& entryObject )
{
  return Save( entryObject, FIELD_ALL );
}

bool Entry::Save( picojson::object& entryObject, const ENTRY_FIELDS fileds )
{
  if (( fileds & FIELD_READONLY ) > 0 )
  {
    entryObject[ "read_only" ] = picojson::value( readOnly ? true : false );
  }
  if (( fileds & FIELD_ACTIVE ) > 0 )
  {
    entryObject[ "active" ] = picojson::value( active ? true : false );
  }
  if ( alias.GetLength() > 0 && ( fileds & FIELD_ALIAS ) > 0 )
  {
    entryObject[ "alias" ] = picojson::value( StringUtils::ToUtf8( alias ));
  }
  if ( info.GetLength() > 0 && ( fileds & FIELD_INFO ) > 0 )
  {
    entryObject[ "info" ] = picojson::value( StringUtils::ToUtf8( info ));
  }
  if ( description.GetLength() > 0 && ( fileds & FIELD_DESCRIPTION ) > 0 )
  {
    entryObject[ "description" ] = picojson::value( StringUtils::ToUtf8( description ));
  }
  return true;
}

bool Entry::Load( picojson::object& entryObject )
{
  readOnly = picojson::getBool( entryObject, "read_only", false );
  active = picojson::getBool( entryObject, "active", false );
  alias = picojson::getWstring( entryObject, "alias", L"" ).c_str();
  info = picojson::getWstring( entryObject, "info", L"" ).c_str();
  description = picojson::getWstring( entryObject, "description", L"" ).c_str();
  return true;
}

void Entry::SetActive( const BOOL l_boolActive )
{
  active = l_boolActive;
}

BOOL Entry::IsActive()
{
  return active;
}

void Entry::SetReadOnly( const BOOL l_boolReadOnly )
{
  readOnly = l_boolReadOnly;
}

void Entry::SetListItem( const int l_intListItem )
{
  listItemIndex = l_intListItem;
}

Entry::Entry( const Entry &l_ceListEntry ) // copy
{
  runtimeId = ++lastRuntimeId;
  listItemIndex = -1;
  *this = l_ceListEntry;
}

int Entry::GetListItem()
{
  return listItemIndex;
}

LPCWSTR Entry::GetAlias()
{
  return alias.GetString();
}

LPCWSTR Entry::GetItemName()
{
  return itemName.GetString();
}

void Entry::SetAlias( LPCWSTR lp_strNewTaskAlias )
{
  alias = lp_strNewTaskAlias;
}

LPCWSTR Entry::GetDescription()
{
  return description.GetString();
}

void Entry::SetDescription( LPCWSTR lp_strNewDescription )
{
  description = lp_strNewDescription;
}

LPCWSTR Entry::GetInfo()
{
  return info.GetString();
}

void Entry::SetInfo( LPCWSTR lp_strInfo )
{
  info = lp_strInfo;
}

TYPE_ENTRY Entry::GetType()
{
  return type;
}

BOOL Entry::IsReadOnly()
{
  return readOnly;
}

BOOL Entry::IsValid( Entry* entryPtr )
{
  BOOL result = FALSE;
  if ( dynamic_cast< LPENTRY >( entryPtr ) != NULL )
  {
    result = TRUE;
  }
  return result;
}
