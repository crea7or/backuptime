// Document modified at : Tuesday, March 24, 2009 11:56:19 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEZEO Time Stamp AddIn. Document modified at : 17 јпрель 2002 г. 05:22:42 , by user : Pavel Sokolov , from computer : CREA7OR
// CEListCtrl.cpp : implementation file
#include "stdafx.h"
#include "resource.h"
#include "CEListCtrl.h"
#include "CEAbstractContainer.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

CEListCtrl::CEListCtrl()
{
  m_boolShowed = FALSE;
  m_boolAllowAutoResize = TRUE;
  CtrlSetContainer( NULL );
}

CEListCtrl::~CEListCtrl()
{}

BEGIN_MESSAGE_MAP( CEListCtrl, CListCtrl )
  //{{AFX_MSG_MAP( CEListCtrl )
  ON_NOTIFY_REFLECT( LVN_GETDISPINFO, OnGetdispinfo )
  ON_WM_SIZE()
  ON_WM_WINDOWPOSCHANGING()
  ON_WM_WINDOWPOSCHANGED()
  //}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL CEListCtrl::CtrlMoveUpItem( const LPENTRY lp_ceItem )
{
  BOOL l_boolResult = FALSE;




  LPENTRY lp_ceEntryUp;
  int l_intItemId = lp_ceItem->GetListItem();
  if ( l_intItemId > 0 )
  {
    lp_ceEntryUp = reinterpret_cast< LPENTRY >( GetItemData( l_intItemId - 1 ));
    lp_ceEntryUp->SetListItem( l_intItemId );
    lp_ceItem->SetListItem( l_intItemId - 1 );

    LVITEM l_stListItem;
    memset( &l_stListItem, 0, sizeof( LVITEM ));
    l_stListItem.mask = LVIF_PARAM | LVIF_TEXT | LVIF_IMAGE | LVIF_STATE;
    l_stListItem.iImage = I_IMAGECALLBACK;
    l_stListItem.pszText = LPSTR_TEXTCALLBACK;
    l_stListItem.lParam = LPARAM( lp_ceItem );
    l_stListItem.iItem = lp_ceItem->GetListItem();
    l_stListItem.state = LVIS_SELECTED | LVIS_FOCUSED;
    l_stListItem.stateMask = LVIS_SELECTED | LVIS_FOCUSED;
    SetItem( &l_stListItem );
    l_stListItem.lParam = LPARAM( lp_ceEntryUp );
    l_stListItem.iItem = lp_ceEntryUp->GetListItem();
    l_stListItem.state = 0;
    SetItem( &l_stListItem );
    SetSelectionMark( lp_ceItem->GetListItem());
    l_boolResult = TRUE;
  }



  return l_boolResult;
}

void CEListCtrl::MakeLastVisible()
{


  int l_intCount = GetItemCount();
  if ( l_intCount > 0 )
  {
    EnsureVisible( l_intCount - 1, FALSE );
  }



}

BOOL CEListCtrl::CtrlAddItem( const LPENTRY lp_ceItem )
{
  BOOL l_boolResult = FALSE;


  LVITEM l_stListItem;
  memset( &l_stListItem, 0, sizeof( LVITEM ));

  l_stListItem.mask = LVIF_PARAM | LVIF_TEXT | LVIF_IMAGE;
  l_stListItem.iImage = I_IMAGECALLBACK;
  l_stListItem.pszText = LPSTR_TEXTCALLBACK;
  l_stListItem.lParam = LPARAM( lp_ceItem );
  l_stListItem.iItem = GetItemCount();

  int l_intItem = InsertItem( &l_stListItem );
  if ( l_intItem != -1 )
  {
    if ( CEEntry::IsValid( lp_ceItem ))
    {
      lp_ceItem->SetListItem( l_intItem );
      CheckColumnsWidth();
      l_boolResult = TRUE;
    }
    else
    {
      DeleteItem( l_intItem );
      //TRACE( "Not valid pointer for adding\n\r" );
    }
  }

  return l_boolResult;
}

BOOL CEListCtrl::CtrlDeleteItem( const LPENTRY lp_ceItem )
{
  int l_intItem;
  BOOL l_boolResult = FALSE;

  l_intItem = FindByData( reinterpret_cast< DWORD >( lp_ceItem ));
  if ( l_intItem != -1 )
  {
    DeleteItem( l_intItem );
    l_boolResult = TRUE;
  }


  return l_boolResult;
}

int CEListCtrl::FindByData( const DWORD lParam )
{
  //	int l_intItem = -1, l_intCounter;

  LVFINDINFO l_stFindItem;
  memset( &l_stFindItem, 0, sizeof( l_stFindItem ));
  l_stFindItem.flags = LVFI_PARAM;
  l_stFindItem.lParam = LPARAM( lParam );

  int l_intItem = FindItem( &l_stFindItem );



  /*
  // problem here
    int l_intItemsCount = GetItemCount();
  //	LPENTRY lp_ceEntry;
    for ( l_intCounter = 0; l_intCounter < l_intItemsCount; l_intCounter++ )
    {
      if ( GetItemData( l_intCounter ) == l_dwordData )
      {
        l_intItem = l_intCounter;
        break;
      }
    }
  */


  return l_intItem;
}

BOOL CEListCtrl::DeleteAllItems()
{
  BOOL l_boolResult = FALSE;



  l_boolResult = CListCtrl::DeleteAllItems();
  if ( l_boolResult )
  {
    int l_intItemsCount = GetItemCount();
    LPENTRY lp_ceEntry;
    for ( int l_intIndex = 0; l_intIndex < l_intItemsCount; l_intIndex++ )
    {
      lp_ceEntry = reinterpret_cast< LPENTRY >( GetItemData( l_intIndex ));
      if ( CEEntry::IsValid( lp_ceEntry ))
      {
        lp_ceEntry->SetListItem( -1 );
      }
    }
  }
  CheckColumnsWidth();




  return l_boolResult;
}

BOOL CEListCtrl::DeleteItem( int nItem )
{
  BOOL l_boolResult = FALSE;



  l_boolResult = CListCtrl::DeleteItem( nItem );
  CheckColumnsWidth();



  return l_boolResult;
}

void CEListCtrl::OnGetdispinfo( NMHDR* pNMHDR, LRESULT* pResult )
{
  LV_DISPINFO* pLVDispInfo = ( LV_DISPINFO* )pNMHDR;

  LVITEM* pItem = &pLVDispInfo->item;
  LPENTRY lp_ceEntry = reinterpret_cast< LPENTRY >( pItem->lParam );
  if ( CEEntry::IsValid( lp_ceEntry ))
  {
    lp_ceEntry->GetListDispInfo( pItem );
  }
  else
  {
    DeleteItem( pItem->iItem );
    //		TRACE( "Not valid pointer for displaying\n\r" );
  }

  *pResult = 0;
}

void CEListCtrl::SubclassList( UINT l_uintID, CWnd* lp_cWnd )
{
  SubclassDlgItem( l_uintID, lp_cWnd );
}

int CEListCtrl::GetSelectedItem( int &l_intSelected )
{
  int l_intCount;
  l_intSelected = -1;
  l_intCount = GetSelectedCount();
  if ( l_intCount == 1 )
  {
    l_intSelected = GetNextItem( l_intSelected, LVNI_SELECTED );
  }
  return l_intCount;
}

void CEListCtrl::OnSize( UINT nType, int cx, int cy )
{
  CListCtrl::OnSize( nType, cx, cy );
}

int CEListCtrl::GetColumnsSize()
{



  int l_intSize = 0;
  int l_intCount = GetColumnsCount();
  if ( l_intCount > 0 )
  {
    for ( int l_intCnt = 0; l_intCnt < l_intCount; l_intCnt++ )
    {
      l_intSize += GetColumnWidth( l_intCnt );
    }
  }



  return l_intSize;
}

int CEListCtrl::GetColumnsCount()
{



  int l_intColumns = 0;
  CHeaderCtrl* lp_mfcListHeader = GetHeaderCtrl();
  l_intColumns = lp_mfcListHeader->GetItemCount();
  if ( l_intColumns < 0 )
  {
    l_intColumns = 0;
  }



  return l_intColumns;
}

void CEListCtrl::DeleteAllColumns()
{


  int l_intColumnCount = GetColumnsCount();
  for ( int l_intCnt = 0; l_intCnt < l_intColumnCount; l_intCnt++ )
  {
    DeleteColumn( 0 );
  }
  CheckColumnsWidth();



}

void CEListCtrl::OnWindowPosChanging( WINDOWPOS FAR* lpwndpos )
{
  CListCtrl::OnWindowPosChanging( lpwndpos );
}

void CEListCtrl::OnWindowPosChanged( WINDOWPOS FAR* lpwndpos )
{
  if ( m_hWnd != NULL )
  {
    if ((( lpwndpos->flags & SWP_NOSIZE )) == 0 && (( lpwndpos->flags & SWP_SHOWWINDOW ) == 0 ))
    {
      SetRedraw( FALSE );      // turn drawing back on
      CheckColumnsWidth();
      SetRedraw( TRUE );      // turn drawing back on
    }
  }
}


void CEListCtrl::CheckColumnsWidth()
{
  int l_intSizesDifference;
  CRect l_mfcNewClientRect;
  GetClientRect( l_mfcNewClientRect );
  l_intSizesDifference = l_mfcNewClientRect.Width() - GetColumnsSize();
  if ( l_intSizesDifference != 0 )
  {
    //		SetLastColumnSize( l_intSizesDifference );
    if ( CEAbstractContainer::IsValid( mp_ceContainer ))
    {
      mp_ceContainer->SetColumnsWidth( this, l_mfcNewClientRect.Width());
    }
  }
}
