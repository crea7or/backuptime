// Document modified at : Tuesday, March 24, 2009 11:56:19 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEZEO Time Stamp AddIn. Document modified at : 17 јпрель 2002 г. 05:22:42 , by user : Pavel Sokolov , from computer : CREA7OR
// CEListCtrl.cpp : implementation file
#include "stdafx.h"

#include "CEListCtrl.h"

#include <vector>

#include "abstract_container.h"
#include "resource.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

CEListCtrl::CEListCtrl() {
  shown_ = FALSE;
  allow_auto_resize_ = TRUE;
  CtrlSetContainer(NULL);
}

CEListCtrl::~CEListCtrl() {
}

BEGIN_MESSAGE_MAP(CEListCtrl, CListCtrl)
//{{AFX_MSG_MAP( CEListCtrl )
ON_NOTIFY_REFLECT(LVN_GETDISPINFO, &CEListCtrl::OnGetdispinfo)
ON_WM_SIZE()
ON_WM_WINDOWPOSCHANGING()
ON_WM_WINDOWPOSCHANGED()
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL CEListCtrl::CtrlMoveUpItem(const EntryPointer item) {
  BOOL result = FALSE;


  EntryPointer entry_ptr_up;
  int item_id = item->GetListItem();
  if (item_id > 0) {
    entry_ptr_up = reinterpret_cast<EntryPointer>(GetItemData(item_id - 1));
    entry_ptr_up->SetListItem(item_id);
    item->SetListItem(item_id - 1);

    LVITEM list_item;
    memset(&list_item, 0, sizeof(LVITEM));
    list_item.mask = LVIF_PARAM | LVIF_TEXT | LVIF_IMAGE | LVIF_STATE;
    list_item.iImage = I_IMAGECALLBACK;
    list_item.pszText = LPSTR_TEXTCALLBACK;
    list_item.lParam = LPARAM(item);
    list_item.iItem = item->GetListItem();
    list_item.state = LVIS_SELECTED | LVIS_FOCUSED;
    list_item.stateMask = LVIS_SELECTED | LVIS_FOCUSED;
    SetItem(&list_item);
    list_item.lParam = LPARAM(entry_ptr_up);
    list_item.iItem = entry_ptr_up->GetListItem();
    list_item.state = 0;
    SetItem(&list_item);
    SetSelectionMark(item->GetListItem());
    result = TRUE;
  }


  return result;
}

void CEListCtrl::MakeLastVisible() {


  int count = GetItemCount();
  if (count > 0) {
    EnsureVisible(count - 1, FALSE);
  }
}

BOOL CEListCtrl::CtrlAddItem(const EntryPointer item) {
  BOOL result = FALSE;


  LVITEM list_item;
  memset(&list_item, 0, sizeof(LVITEM));

  list_item.mask = LVIF_PARAM | LVIF_TEXT | LVIF_IMAGE;
  list_item.iImage = I_IMAGECALLBACK;
  list_item.pszText = LPSTR_TEXTCALLBACK;
  list_item.lParam = LPARAM(item);
  list_item.iItem = GetItemCount();

  int item_index = InsertItem(&list_item);
  if (item_index != -1) {
    if (Entry::IsValid(item)) {
      item->SetListItem(item_index);
      CheckColumnsWidth();
      result = TRUE;
    } else {
      DeleteItem(item_index);
      // TRACE( "Not valid pointer for adding\n\r" );
    }
  }

  return result;
}

BOOL CEListCtrl::CtrlDeleteItem(const EntryPointer item) {
  int item_index;
  BOOL result = FALSE;

  item_index = FindByData(reinterpret_cast<DWORD_PTR>(item));
  if (item_index != -1) {
    DeleteItem(item_index);
    result = TRUE;
  }


  return result;
}

int CEListCtrl::FindByData(const DWORD_PTR lParam) {
  //	int l_intItem = -1, l_intCounter;

  LVFINDINFO find_item;
  memset(&find_item, 0, sizeof(find_item));
  find_item.flags = LVFI_PARAM;
  find_item.lParam = LPARAM(lParam);

  int item_index = FindItem(&find_item);


  /*
  // problem here
    int l_intItemsCount = GetItemCount();
  //	LPENTRY entryPtr;
    for ( l_intCounter = 0; l_intCounter < l_intItemsCount; l_intCounter++ )
    {
      if ( GetItemData( l_intCounter ) == l_dwordData )
      {
        l_intItem = l_intCounter;
        break;
      }
    }
  */


  return item_index;
}

BOOL CEListCtrl::DeleteAllItems() {
  std::vector<Entry*> observers;
  for (int index = 0; index < GetItemCount(); ++index)
    observers.push_back(reinterpret_cast<Entry*>(GetItemData(index)));
  const BOOL result = CListCtrl::DeleteAllItems();
  if (result) {
    for (Entry* entry : observers) {
      if (Entry::IsValid(entry))
        entry->SetListItem(-1);
    }
  }
  CheckColumnsWidth();
  return result;
}

BOOL CEListCtrl::DeleteItem(int n_item) {
  if (n_item < 0 || n_item >= GetItemCount())
    return FALSE;
  auto* removed = reinterpret_cast<Entry*>(GetItemData(n_item));
  const BOOL result = CListCtrl::DeleteItem(n_item);
  if (result) {
    if (Entry::IsValid(removed))
      removed->SetListItem(-1);
    for (int index = n_item; index < GetItemCount(); ++index) {
      auto* entry = reinterpret_cast<Entry*>(GetItemData(index));
      if (Entry::IsValid(entry))
        entry->SetListItem(index);
    }
  }
  CheckColumnsWidth();
  return result;
}

void CEListCtrl::OnGetdispinfo(NMHDR* notification, LRESULT* result) {
  LV_DISPINFO* p_lv_disp_info = (LV_DISPINFO*)notification;

  LVITEM* p_item = &p_lv_disp_info->item;
  EntryPointer entry = reinterpret_cast<EntryPointer>(p_item->lParam);
  if (Entry::IsValid(entry)) {
    entry->GetListDispInfo(p_item);
  } else {
    DeleteItem(p_item->iItem);
    //		TRACE( "Not valid pointer for displaying\n\r" );
  }

  *result = 0;
}

void CEListCtrl::SubclassList(UINT control_id, CWnd* c_wnd) {
  SubclassDlgItem(control_id, c_wnd);
}

int CEListCtrl::GetSelectedItem(int& selected) {
  int count;
  selected = -1;
  count = GetSelectedCount();
  if (count == 1) {
    selected = GetNextItem(selected, LVNI_SELECTED);
  }
  return count;
}

void CEListCtrl::OnSize(UINT n_type, int cx, int cy) {
  CListCtrl::OnSize(n_type, cx, cy);
}

int CEListCtrl::GetColumnsSize() {


  int size = 0;
  int count = GetColumnsCount();
  if (count > 0) {
    for (int cnt = 0; cnt < count; cnt++) {
      size += GetColumnWidth(cnt);
    }
  }


  return size;
}

int CEListCtrl::GetColumnsCount() {


  int columns = 0;
  CHeaderCtrl* list_header = GetHeaderCtrl();
  if (!list_header) {
    return 0;
  }
  columns = list_header->GetItemCount();
  if (columns < 0) {
    columns = 0;
  }


  return columns;
}

void CEListCtrl::DeleteAllColumns() {


  int column_count = GetColumnsCount();
  for (int cnt = 0; cnt < column_count; cnt++) {
    DeleteColumn(0);
  }
  CheckColumnsWidth();
}

void CEListCtrl::OnWindowPosChanging(WINDOWPOS FAR* lpwndpos) {
  CListCtrl::OnWindowPosChanging(lpwndpos);
}

void CEListCtrl::OnWindowPosChanged(WINDOWPOS FAR* lpwndpos) {
  if (m_hWnd != NULL) {
    if (((lpwndpos->flags & SWP_NOSIZE)) == 0 && ((lpwndpos->flags & SWP_SHOWWINDOW) == 0)) {
      SetRedraw(FALSE);  // turn drawing back on
      CheckColumnsWidth();
      SetRedraw(TRUE);  // turn drawing back on
    }
  }
}

void CEListCtrl::CheckColumnsWidth() {
  int sizes_difference;
  CRect new_client_rect;
  GetClientRect(new_client_rect);
  sizes_difference = new_client_rect.Width() - GetColumnsSize();
  if (sizes_difference != 0) {
    //		SetLastColumnSize( l_intSizesDifference );
    if (AbstractContainer::IsValid(container_)) {
      container_->SetColumnsWidth(this, new_client_rect.Width());
    }
  }
}
