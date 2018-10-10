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
  LPENTRY lp_ceEntry;
  LPABSTRACTCONTAINER lp_ceContainer;
  lp_ceContainer = const_cast< LPABSTRACTCONTAINER >( &l_ceAbstractContainer );
  lp_ceEntry = lp_ceContainer->GetFirstEntry();
  while ( lp_ceEntry != NULL )
  {
    AddEntry( lp_ceEntry->GetNewCopy());
    lp_ceEntry = lp_ceContainer->GetNextEntry();
  };

  //	m_boolTwoColumns = l_ceAbstractContainer

  return *this;
}

/*LPENTRY CEAbstractContainer::GetEntry( const int l_intIndex )
{
  LPENTRY lp_ceEntry = NULL;
  if ( GetEntriesCount() > l_intIndex  )
  {
    lp_ceEntry = m_caEntrys[ l_intIndex ];
  }
  return lp_ceEntry;
}*/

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
  LPENTRY lp_ceEntry;
  for ( int l_intCnt = 0; l_intCnt < l_intSize; l_intCnt++ )
  {
    lp_ceEntry = m_caEntrys[ l_intCnt ];
    if ( l_boolOnlyNew )
    {
      if ( lp_ceEntry->GetListItem() == -1 )
      {
        lp_ceListCtrl->CtrlAddItem( lp_ceEntry );
      }
    }
    else
    {
      lp_ceListCtrl->CtrlAddItem( lp_ceEntry );
    }
  }
}

BOOL CEAbstractContainer::EditEntry( const LPELISTCTRL lp_ceListCtrl, DWORD l_dwordValue )
{
  BOOL l_boolResult = FALSE;
  LPENTRY lp_ceEntry = GetEntryFromList( lp_ceListCtrl );
  if ( lp_ceEntry != NULL )
  {
    lp_ceEntry->SetInEdit( TRUE );
    if ( lp_ceEntry->Edit( l_dwordValue ))
    {
      lp_ceListCtrl->RedrawItems( 0, lp_ceListCtrl->GetItemCount());
    }
    lp_ceEntry->SetInEdit( FALSE );
  }
  return l_boolResult;
}

int CEAbstractContainer::AddNew( const TYPE_ENTRY l_enType, DWORD l_dwordValue, const LPELISTCTRL lp_ceListCtrl )
{
  int l_intReturn = -1;
  LPENTRY lp_ceEntry = GetNew( l_enType );
  if ( lp_ceEntry != NULL )
  {
    if ( lp_ceEntry->Edit( l_dwordValue ))
    {
      l_intReturn = AddAndList( lp_ceEntry, lp_ceListCtrl );
    }
    else
    {
      delete lp_ceEntry;
    }
  }
  return l_intReturn;
}

int CEAbstractContainer::AddAndList( const LPENTRY lp_ceEntry, const LPELISTCTRL lp_ceListCtrl )
{
  int l_intReturn = -1;
  l_intReturn = AddEntry( lp_ceEntry );
  if ( lp_ceListCtrl != NULL )
  {
    lp_ceListCtrl->CtrlAddItem( lp_ceEntry );
    lp_ceListCtrl->MakeLastVisible();
  }
  return l_intReturn;
}

BOOL CEAbstractContainer::AddNewCopy( const LPENTRY lp_ceEntry, const LPELISTCTRL lp_ceListCtrl )
{
  BOOL l_boolResult = FALSE;
  CString l_csText;
  LPENTRY lp_ceNewEntry = lp_ceEntry->GetNewCopy();
  if ( lp_ceNewEntry != NULL )
  {
    Core()->GetLanguage()->GetString( 0x00, 0x27, &l_csText );
    l_csText += _T( " " );
    l_csText += lp_ceNewEntry->GetAlias();
    lp_ceNewEntry->SetAlias( l_csText );
    if ( lp_ceNewEntry->Edit())
    {
      AddAndList( lp_ceNewEntry, lp_ceListCtrl );
      l_boolResult = TRUE;
    }
    else
    {
      delete lp_ceNewEntry;
    }
  }
  return l_boolResult;
}

BOOL CEAbstractContainer::DeleteEntry( const LPENTRY lp_ceEntry )
{
  BOOL l_boolReturn = FALSE;
  int l_intCnt = SearchBy( lp_ceEntry );
  CString l_csLogText, l_csText;
  if ( l_intCnt != -1 )
  {
    Core()->GetLanguage()->GetString( 0x00, 0x02, &l_csText );
    l_csLogText.Format( l_csText, lp_ceEntry->GetItemName(), lp_ceEntry->GetAlias());

    m_caEntrys.SelfRemoveAt( l_intCnt );

    Core()->GetMessages()->AddMessage( l_csLogText, MICON_INFO );
    l_boolReturn = TRUE;
  }
  return l_boolReturn;
}

BOOL CEAbstractContainer::DeleteEntryPlus( const LPELISTCTRL lp_ceListCtrl )
{
  BOOL l_boolReturn = FALSE;
  LPENTRY lp_ceEntry = GetEntryFromList( lp_ceListCtrl );
  CString l_csLogText, l_csText;
  if ( lp_ceEntry != NULL )
  {
    Core()->GetLanguage()->GetString( 0x01, 0x01, &l_csText );
    l_csLogText.Format( l_csText, lp_ceEntry->GetItemName(), lp_ceEntry->GetAlias());
    if ( Core()->GetLanguage()->Question( l_csLogText ))
    {
      lp_ceListCtrl->CtrlDeleteItem( lp_ceEntry );
      DeleteEntry( lp_ceEntry );
      l_boolReturn = TRUE;
    }
  }
  else
  {
    Core()->GetLanguage()->Warning( 0x05 );
  }
  return l_boolReturn;
}

int CEAbstractContainer::SearchBy( const LPENTRY lp_ceEntry )
{
  int l_intResult = -1;
  int l_intSize = m_caEntrys.GetSize();
  for ( int l_intCnt = 0; l_intCnt < l_intSize; l_intCnt++ )
  {
    if ( m_caEntrys[ l_intCnt ] == lp_ceEntry )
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
  LPENTRY lp_ceEntry;
  int l_intSize = m_caEntrys.GetSize();
  for ( int l_intCnt = 0; l_intCnt < l_intSize; l_intCnt++ )
  {
    lp_ceEntry = m_caEntrys[ l_intCnt ];
    if ( lp_ceEntry->CompareAlias( lp_strAlias ))
    {
      return lp_ceEntry;
    }
  }
  return NULL;
}

/*
LPENTRY CEAbstractContainer::AddNewEntryPlus( const LPELISTCTRL lp_ceListCtrl )
{
  LPENTRY lp_ceEntry;
  lp_ceEntry = AddNewEntry();
  if ( lp_ceEntry != NULL )
  {
    lp_ceListCtrl->CtrlAddItem( lp_ceEntry );
  }
  return lp_ceEntry;
}


BOOL CEAbstractContainer::EditEntryPlus( const LPELISTCTRL lp_ceListCtrl )
{
  BOOL l_boolResult = FALSE;
  LPENTRY lp_ceEntry = GetEntryFromList( lp_ceListCtrl );
  if ( lp_ceEntry != NULL )
  {
    l_boolResult = EditEntry( lp_ceEntry );
    lp_ceListCtrl->RedrawItems( 0 , lp_ceListCtrl->GetItemCount());
  }
  return l_boolResult;
}
*/

BOOL CEAbstractContainer::IsSelectedReadOnly( const LPELISTCTRL lp_ceListCtrl )
{
  BOOL l_boolReturn = TRUE;
  LPENTRY lp_ceEntry = GetEntryFromList( lp_ceListCtrl );
  if ( lp_ceEntry != NULL )
  {
    l_boolReturn = lp_ceEntry->IsReadOnly();
  }
  return l_boolReturn;
}

LPENTRY CEAbstractContainer::GetEntryFromList( const LPELISTCTRL lp_ceListCtrl )
{
  LPENTRY lp_ceEntry = NULL;
  int l_intListItem;
  if ( lp_ceListCtrl->GetSelectedItem( l_intListItem ) == 1 )
  {
    lp_ceEntry = reinterpret_cast< LPENTRY >( lp_ceListCtrl->GetItemData( l_intListItem ));
    //		lp_ceEntry->SetListItem( l_intListItem );
  }
  return lp_ceEntry;
}

LPCTSTR CEAbstractContainer::GetEntrysNamesList()
{
  m_csEntrysNamesList.Empty();
  LPENTRY lp_ceEntry;
  lp_ceEntry = GetFirstEntry();
  while ( lp_ceEntry != NULL )
  {
    if ( !m_csEntrysNamesList.IsEmpty())
    {
      m_csEntrysNamesList += _T( ", " );
    }
    m_csEntrysNamesList += lp_ceEntry->GetAlias();
    lp_ceEntry = GetNextEntry();
  }
  return m_csEntrysNamesList;
}

BOOL CEAbstractContainer::Serialize( CArchive* lp_mfcArchive )
{
  BOOL l_boolResult = TRUE;
  BYTE l_byteValue;
  LPENTRY lp_ceEntry = NULL;
  int l_intCount = 0;


  try
  {

    if ( lp_mfcArchive->IsStoring())
    {
      l_intCount = m_caEntrys.GetSize();
      *lp_mfcArchive << m_dwordVersion;
      *lp_mfcArchive << l_intCount;
      lp_ceEntry = GetFirstEntry();
      while ( lp_ceEntry != NULL )
      {
        l_byteValue = BYTE( lp_ceEntry->GetType());
        *lp_mfcArchive << l_byteValue;
        lp_ceEntry->Serialize( lp_mfcArchive );
        lp_ceEntry = GetNextEntry();
      }
    }
    else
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
        lp_ceEntry = GetNew( TYPE_ENTRY( l_byteValue ));
        if ( lp_ceEntry != NULL )
        {
          if ( lp_ceEntry->Serialize( lp_mfcArchive ))
          {
            AddEntry( lp_ceEntry );
            lp_ceEntry = NULL;
          }
        }

      }
    }

  }
  catch ( CException* e )
  {
    e->Delete();
    if ( lp_ceEntry != NULL )
    {
      delete lp_ceEntry;
    }
  }

  return l_boolResult;
}

BOOL CEAbstractContainer::IsValid( CEAbstractContainer* lp_ceContainer )
{
  BOOL l_boolResult = FALSE;
  if ( dynamic_cast< LPABSTRACTCONTAINER >( lp_ceContainer ) != NULL )
  {
    l_boolResult = TRUE;
  }
  return l_boolResult;
}

