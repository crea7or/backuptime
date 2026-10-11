// Document modified at : Saturday, March 20, 2010 5:22:55 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEAbstractContainer.cpp: implementation of the CEAbstractContainer class.
#include "stdafx.h"
#include "abstract_container.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

AbstractContainer::AbstractContainer()
{
  m_boolUserAccess = TRUE;
  m_boolTwoColumns = FALSE;
}

AbstractContainer::~AbstractContainer()
{}

AbstractContainer::AbstractContainer( const AbstractContainer &l_ceAbstractContainer )
{
  *this = l_ceAbstractContainer;
}

AbstractContainer& AbstractContainer::operator=(const AbstractContainer& other) {
  if (this == &other) {
    return *this;
  }
  std::vector<std::unique_ptr<Entry>> copies;
  copies.reserve(other.entries.size());
  for (const auto& entry : other.entries) {
    copies.push_back(std::unique_ptr<Entry>(entry->GetNewCopy()));
  }
  entries.swap(copies);
  entry_iterator_ = 0;
  m_boolUserAccess = other.m_boolUserAccess;
  m_boolTwoColumns = other.m_boolTwoColumns;
  return *this;
}

void AbstractContainer::AddListCtrlColumns( LPELISTCTRL listCtrlPtr, const BOOL twoColumns )
{
  m_boolTwoColumns = twoColumns;
  listCtrlPtr->CtrlSetContainer( this );

  DWORD l_dwordFlags = LVS_EX_FULLROWSELECT;
  if ( Core()->GetInterfaceSet()->listCtrlGrid )
  {
    l_dwordFlags |= LVS_EX_GRIDLINES;
  }
  listCtrlPtr->SetExtendedStyle( l_dwordFlags );
  listCtrlPtr->SetImageList( Core()->GetImages()->GetSmallImagesList(), LVSIL_SMALL );
}

void AbstractContainer::AddItemsToListCtrl( const LPELISTCTRL listCtrlPtr, const BOOL l_boolOnlyNew )
{
  listCtrlPtr->CtrlSetContainer( this );
  int l_intSize = GetEntriesCount();
  LPENTRY entryPtr;
  for ( int cnt = 0; cnt < l_intSize; cnt++ )
  {
    entryPtr = entries[ cnt ].get();
    if ( l_boolOnlyNew )
    {
      if ( entryPtr->GetListItem() == -1 )
      {
        listCtrlPtr->CtrlAddItem( entryPtr );
      }
    }
    else
    {
      listCtrlPtr->CtrlAddItem( entryPtr );
    }
  }
}

BOOL AbstractContainer::EditEntry( const LPELISTCTRL listCtrlPtr, DWORD l_dwordValue )
{
  BOOL result = FALSE;
  LPENTRY entryPtr = GetEntryFromList( listCtrlPtr );
  if ( entryPtr != NULL )
  {
    if ( entryPtr->Edit( l_dwordValue ))
    {
      listCtrlPtr->RedrawItems( 0, listCtrlPtr->GetItemCount());
    }
  }
  return result;
}

int AbstractContainer::AddNew( const TYPE_ENTRY entryType, DWORD l_dwordValue, const LPELISTCTRL listCtrlPtr )
{
  int l_intReturn = -1;
  LPENTRY entryPtr = GetNew( entryType );
  if ( entryPtr != NULL )
  {
    if ( entryPtr->Edit( l_dwordValue ))
    {
      l_intReturn = AddAndList( entryPtr, listCtrlPtr );
    }
    else
    {
      delete entryPtr;
    }
  }
  return l_intReturn;
}

int AbstractContainer::AddAndList( const LPENTRY entryPtr, const LPELISTCTRL listCtrlPtr )
{
  int l_intReturn = -1;
  l_intReturn = AddEntry( entryPtr );
  if ( listCtrlPtr != NULL )
  {
    listCtrlPtr->CtrlAddItem( entryPtr );
    listCtrlPtr->MakeLastVisible();
  }
  return l_intReturn;
}

BOOL AbstractContainer::AddNewCopy( const LPENTRY entryPtr, const LPELISTCTRL listCtrlPtr )
{
  BOOL result = FALSE;
  CString l_csText;
  LPENTRY lp_ceNewEntry = entryPtr->GetNewCopy();
  if ( lp_ceNewEntry != NULL )
  {
    Core()->GetLanguage()->GetString( 0x00, 0x27, &l_csText );
    l_csText += _T( " " );
    l_csText += lp_ceNewEntry->GetAlias();
    lp_ceNewEntry->SetAlias( l_csText );
    if ( lp_ceNewEntry->Edit())
    {
      AddAndList( lp_ceNewEntry, listCtrlPtr );
      result = TRUE;
    }
    else
    {
      delete lp_ceNewEntry;
    }
  }
  return result;
}

BOOL AbstractContainer::DeleteEntry( const LPENTRY entryPtr )
{
  BOOL l_boolReturn = FALSE;
  int cnt = SearchBy( entryPtr );
  CString l_csLogText, l_csText;
  if ( cnt != -1 )
  {
    Core()->GetLanguage()->GetString( 0x00, 0x02, &l_csText );
    l_csLogText.Format( l_csText, entryPtr->GetItemName(), entryPtr->GetAlias());

    entries.erase(entries.begin() + cnt);

    Core()->GetMessages()->AddMessage( l_csLogText, MICON_INFO );
    l_boolReturn = TRUE;
  }
  return l_boolReturn;
}

BOOL AbstractContainer::DeleteEntryPlus( const LPELISTCTRL listCtrlPtr )
{
  BOOL l_boolReturn = FALSE;
  LPENTRY entryPtr = GetEntryFromList( listCtrlPtr );
  CString l_csLogText, l_csText;
  if ( entryPtr != NULL )
  {
    Core()->GetLanguage()->GetString( 0x01, 0x01, &l_csText );
    l_csLogText.Format( l_csText, entryPtr->GetItemName(), entryPtr->GetAlias());
    if ( Core()->GetLanguage()->Question( l_csLogText ))
    {
      listCtrlPtr->CtrlDeleteItem( entryPtr );
      DeleteEntry( entryPtr );
      l_boolReturn = TRUE;
    }
  }
  else
  {
    Core()->GetLanguage()->Warning( 0x05 );
  }
  return l_boolReturn;
}

int AbstractContainer::SearchBy( const LPENTRY entryPtr )
{
  int l_intResult = -1;
  int l_intSize = GetEntriesCount();
  for ( int cnt = 0; cnt < l_intSize; cnt++ )
  {
    if ( entries[ cnt ].get() == entryPtr )
    {
      l_intResult = cnt;
      break;
    }
  }
  return l_intResult;
}

int AbstractContainer::SearchBy( LPCWSTR lp_strAlias )
{
  int l_intSize = GetEntriesCount();
  for ( int cnt = 0; cnt < l_intSize; cnt++ )
  {
    if ( entries[ cnt ]->CompareAlias( lp_strAlias ))
    {
      return cnt;
    }
  }
  return -1;
}

LPENTRY AbstractContainer::GetByAlias( LPCWSTR lp_strAlias )
{
  LPENTRY entryPtr;
  int l_intSize = GetEntriesCount();
  for ( int cnt = 0; cnt < l_intSize; cnt++ )
  {
    entryPtr = entries[ cnt ].get();
    if ( entryPtr->CompareAlias( lp_strAlias ))
    {
      return entryPtr;
    }
  }
  return NULL;
}

BOOL AbstractContainer::IsSelectedReadOnly( const LPELISTCTRL listCtrlPtr )
{
  BOOL l_boolReturn = TRUE;
  LPENTRY entryPtr = GetEntryFromList( listCtrlPtr );
  if ( entryPtr != NULL )
  {
    l_boolReturn = entryPtr->IsReadOnly();
  }
  return l_boolReturn;
}

LPENTRY AbstractContainer::GetEntryFromList( const LPELISTCTRL listCtrlPtr )
{
  LPENTRY entryPtr = NULL;
  int l_intListItem;
  if ( listCtrlPtr->GetSelectedItem( l_intListItem ) == 1 )
  {
    entryPtr = reinterpret_cast< LPENTRY >( listCtrlPtr->GetItemData( l_intListItem ));
  }
  return entryPtr;
}

LPCWSTR AbstractContainer::GetEntrysNamesList()
{
  m_csEntrysNamesList.Empty();
  LPENTRY entryPtr;
  entryPtr = GetFirstEntry();
  while ( entryPtr != NULL )
  {
    if ( !m_csEntrysNamesList.IsEmpty())
    {
      m_csEntrysNamesList += _T( ", " );
    }
    m_csEntrysNamesList += entryPtr->GetAlias();
    entryPtr = GetNextEntry();
  }
  return m_csEntrysNamesList;
}

bool AbstractContainer::Load( picojson::object& entryObject, const LPSTR name )
{
  // true for empty array
  bool result = true;

  auto filtersIter = entryObject.find( name );
  if ( filtersIter != entryObject.end() && filtersIter->second.is<picojson::array>() )
  {
    picojson::array& jsonArray = filtersIter->second.get<picojson::array>();

    LPENTRY entryPtr;
    int64_t entryType;
    // iterate over all oobjects in array
    for ( picojson::value::array::const_iterator objectIterator = jsonArray.begin(); objectIterator != jsonArray.end(); ++objectIterator )
    {
      // should be object
      if ( objectIterator->is<picojson::object>() )
      {
        picojson::object entryObject = objectIterator->get<picojson::object>();
        // should contain numeric field type
        entryType = picojson::getInt64( entryObject, "type", -1 );
        if ( entryType != -1 )
        {
          entryPtr = entryPtr = GetNew( TYPE_ENTRY( entryType ) );
          if ( entryPtr != NULL )
          {
            // valid entry
            result = entryPtr->Load( entryObject );
            if ( result )
            {
              // success load
              AddEntry( entryPtr );
            }
            else
            {
              // delete bad object
              delete entryPtr;
              break;
            }
          }
        }
      }
    }
  }
  return result;
}

bool AbstractContainer::Save( picojson::object& entryObject, const LPSTR name )
{
  bool result = FALSE;

  picojson::array jsonArray;
  LPENTRY entryPtr = GetFirstEntry();
  if ( entryPtr != NULL )
  {
    do
    {
      picojson::object entryObject;
      entryObject[ "type" ] = picojson::value(( int64_t )entryPtr->GetType());
      result = entryPtr->Save( entryObject );
      if ( result )
      {
        jsonArray.push_back( picojson::value( entryObject ));
      }
    } while ( entryPtr = GetNextEntry(), ( entryPtr != NULL && result == true ));
  }

  entryObject[ name ].set< picojson::value::array >( jsonArray );

  return result;
}

BOOL AbstractContainer::IsValid( AbstractContainer* containerPtr )
{
  BOOL result = FALSE;
  if ( dynamic_cast< LPABSTRACTCONTAINER >( containerPtr ) != NULL )
  {
    result = TRUE;
  }
  return result;
}
