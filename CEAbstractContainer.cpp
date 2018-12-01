// Document modified at : Saturday, March 20, 2010 5:22:55 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEAbstractContainer.cpp: implementation of the CEAbstractContainer class.
#include "stdafx.h"
#include "CEAbstractContainer.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEAbstractContainer::CEAbstractContainer()
{
  SetVersion( 0 );
  m_boolUserAccess = TRUE;
}

CEAbstractContainer::~CEAbstractContainer()
{}

CEAbstractContainer::CEAbstractContainer( const CEAbstractContainer &l_ceAbstractContainer )
{
  *this = l_ceAbstractContainer;
}

CEAbstractContainer& CEAbstractContainer::operator=( const CEAbstractContainer& l_ceAbstractContainer )
{
  DeleteAll();
  LPENTRY entryPtr;
  LPABSTRACTCONTAINER containerPtr;
  containerPtr = const_cast< LPABSTRACTCONTAINER >( &l_ceAbstractContainer );
  entryPtr = containerPtr->GetFirstEntry();
  while ( entryPtr != NULL )
  {
    AddEntry( entryPtr->GetNewCopy());
    entryPtr = containerPtr->GetNextEntry();
  };

  return *this;
}

void CEAbstractContainer::AddListCtrlColumns( LPELISTCTRL lp_ceListCtrl, const BOOL l_boolTwoColumns )
{
  m_boolTwoColumns = l_boolTwoColumns;
  lp_ceListCtrl->CtrlSetContainer( this );

  DWORD l_dwordFlags = LVS_EX_FULLROWSELECT;
  if ( Core()->GetInterfaceSet()->m_boolListCtrlGrid )
  {
    l_dwordFlags |= LVS_EX_GRIDLINES;
  }
  lp_ceListCtrl->SetExtendedStyle( l_dwordFlags );
  lp_ceListCtrl->SetImageList( Core()->GetImages()->GetSmallImagesList(), LVSIL_SMALL );
}

void CEAbstractContainer::AddItemsToListCtrl( const LPELISTCTRL lp_ceListCtrl, const BOOL l_boolOnlyNew )
{
  lp_ceListCtrl->CtrlSetContainer( this );
  int l_intSize = m_caEntrys.GetSize();
  LPENTRY entryPtr;
  for ( int l_intCnt = 0; l_intCnt < l_intSize; l_intCnt++ )
  {
    entryPtr = m_caEntrys[ l_intCnt ];
    if ( l_boolOnlyNew )
    {
      if ( entryPtr->GetListItem() == -1 )
      {
        lp_ceListCtrl->CtrlAddItem( entryPtr );
      }
    }
    else
    {
      lp_ceListCtrl->CtrlAddItem( entryPtr );
    }
  }
}

BOOL CEAbstractContainer::EditEntry( const LPELISTCTRL lp_ceListCtrl, DWORD l_dwordValue )
{
  BOOL result = FALSE;
  LPENTRY entryPtr = GetEntryFromList( lp_ceListCtrl );
  if ( entryPtr != NULL )
  {
    entryPtr->SetInEdit( TRUE );
    if ( entryPtr->Edit( l_dwordValue ))
    {
      lp_ceListCtrl->RedrawItems( 0, lp_ceListCtrl->GetItemCount());
    }
    entryPtr->SetInEdit( FALSE );
  }
  return result;
}

int CEAbstractContainer::AddNew( const TYPE_ENTRY l_enType, DWORD l_dwordValue, const LPELISTCTRL lp_ceListCtrl )
{
  int l_intReturn = -1;
  LPENTRY entryPtr = GetNew( l_enType );
  if ( entryPtr != NULL )
  {
    if ( entryPtr->Edit( l_dwordValue ))
    {
      l_intReturn = AddAndList( entryPtr, lp_ceListCtrl );
    }
    else
    {
      delete entryPtr;
    }
  }
  return l_intReturn;
}

int CEAbstractContainer::AddAndList( const LPENTRY entryPtr, const LPELISTCTRL lp_ceListCtrl )
{
  int l_intReturn = -1;
  l_intReturn = AddEntry( entryPtr );
  if ( lp_ceListCtrl != NULL )
  {
    lp_ceListCtrl->CtrlAddItem( entryPtr );
    lp_ceListCtrl->MakeLastVisible();
  }
  return l_intReturn;
}

BOOL CEAbstractContainer::AddNewCopy( const LPENTRY entryPtr, const LPELISTCTRL lp_ceListCtrl )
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
      AddAndList( lp_ceNewEntry, lp_ceListCtrl );
      result = TRUE;
    }
    else
    {
      delete lp_ceNewEntry;
    }
  }
  return result;
}

BOOL CEAbstractContainer::DeleteEntry( const LPENTRY entryPtr )
{
  BOOL l_boolReturn = FALSE;
  int l_intCnt = SearchBy( entryPtr );
  CString l_csLogText, l_csText;
  if ( l_intCnt != -1 )
  {
    Core()->GetLanguage()->GetString( 0x00, 0x02, &l_csText );
    l_csLogText.Format( l_csText, entryPtr->GetItemName(), entryPtr->GetAlias());

    m_caEntrys.SelfRemoveAt( l_intCnt );

    Core()->GetMessages()->AddMessage( l_csLogText, MICON_INFO );
    l_boolReturn = TRUE;
  }
  return l_boolReturn;
}

BOOL CEAbstractContainer::DeleteEntryPlus( const LPELISTCTRL lp_ceListCtrl )
{
  BOOL l_boolReturn = FALSE;
  LPENTRY entryPtr = GetEntryFromList( lp_ceListCtrl );
  CString l_csLogText, l_csText;
  if ( entryPtr != NULL )
  {
    Core()->GetLanguage()->GetString( 0x01, 0x01, &l_csText );
    l_csLogText.Format( l_csText, entryPtr->GetItemName(), entryPtr->GetAlias());
    if ( Core()->GetLanguage()->Question( l_csLogText ))
    {
      lp_ceListCtrl->CtrlDeleteItem( entryPtr );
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

int CEAbstractContainer::SearchBy( const LPENTRY entryPtr )
{
  int l_intResult = -1;
  int l_intSize = m_caEntrys.GetSize();
  for ( int l_intCnt = 0; l_intCnt < l_intSize; l_intCnt++ )
  {
    if ( m_caEntrys[ l_intCnt ] == entryPtr )
    {
      l_intResult = l_intCnt;
      break;
    }
  }
  return l_intResult;
}

int CEAbstractContainer::SearchBy( LPCTSTR lp_strAlias )
{
  int l_intSize = m_caEntrys.GetSize();
  for ( int l_intCnt = 0; l_intCnt < l_intSize; l_intCnt++ )
  {
    if ( m_caEntrys[ l_intCnt ]->CompareAlias( lp_strAlias ))
    {
      return l_intCnt;
    }
  }
  return -1;
}

LPENTRY CEAbstractContainer::GetByAlias( LPCTSTR lp_strAlias )
{
  LPENTRY entryPtr;
  int l_intSize = m_caEntrys.GetSize();
  for ( int l_intCnt = 0; l_intCnt < l_intSize; l_intCnt++ )
  {
    entryPtr = m_caEntrys[ l_intCnt ];
    if ( entryPtr->CompareAlias( lp_strAlias ))
    {
      return entryPtr;
    }
  }
  return NULL;
}

BOOL CEAbstractContainer::IsSelectedReadOnly( const LPELISTCTRL lp_ceListCtrl )
{
  BOOL l_boolReturn = TRUE;
  LPENTRY entryPtr = GetEntryFromList( lp_ceListCtrl );
  if ( entryPtr != NULL )
  {
    l_boolReturn = entryPtr->IsReadOnly();
  }
  return l_boolReturn;
}

LPENTRY CEAbstractContainer::GetEntryFromList( const LPELISTCTRL lp_ceListCtrl )
{
  LPENTRY entryPtr = NULL;
  int l_intListItem;
  if ( lp_ceListCtrl->GetSelectedItem( l_intListItem ) == 1 )
  {
    entryPtr = reinterpret_cast< LPENTRY >( lp_ceListCtrl->GetItemData( l_intListItem ));
  }
  return entryPtr;
}

LPCTSTR CEAbstractContainer::GetEntrysNamesList()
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

BOOL CEAbstractContainer::Serialize( CArchive* lp_mfcArchive )
{
  BOOL result = TRUE;
  BYTE l_byteValue;
  LPENTRY entryPtr = NULL;
  int l_intCount = 0;

  try
  {
    if ( lp_mfcArchive->IsStoring() == FALSE )
    {
      if ( Core()->GetSystemSet()->m_dwordBuild > 3043 )
      {
        *lp_mfcArchive >> m_dwordVersion;
      }
      else
      {
        m_dwordVersion = 0;
      }
      *lp_mfcArchive >> l_intCount;
      for ( int l_intIndex = 0; l_intIndex < l_intCount; l_intIndex++ )
      {
        *lp_mfcArchive >> l_byteValue;
        entryPtr = GetNew( TYPE_ENTRY( l_byteValue ));
        if ( entryPtr != NULL )
        {
          if ( entryPtr->Serialize( lp_mfcArchive ))
          {
            AddEntry( entryPtr );
            entryPtr = NULL;
          }
          else
          {
            delete entryPtr;
          }
        }
      }
    }
  }
  catch ( CException* e )
  {
    e->Delete();
    if ( entryPtr != NULL )
    {
      delete entryPtr;
    }
  }

  return result;
}

bool CEAbstractContainer::Load( picojson::object& entryObject, const LPSTR name )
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

bool CEAbstractContainer::Save( picojson::object& entryObject, const LPSTR name )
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

BOOL CEAbstractContainer::IsValid( CEAbstractContainer* containerPtr )
{
  BOOL result = FALSE;
  if ( dynamic_cast< LPABSTRACTCONTAINER >( containerPtr ) != NULL )
  {
    result = TRUE;
  }
  return result;
}
