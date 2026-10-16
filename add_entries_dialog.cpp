// Document modified at : Sunday, May 16, 2010 4:08:46 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEAddEntrysDlg.cpp : implementation file
#include "stdafx.h"

#include "add_entries_dialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


DWORD g_controls008[] = {LNG_ADD_ITEMS_SELECT_THE_ITEMS_YOU_WANT_TO_ADD,
                         IDC_08_STATIC_HEADTEXT,
                         LNG_COMMON_OK,
                         IDOK,
                         LNG_COMMON_CANCEL,
                         IDCANCEL,
                         LNG_COMMON_NEW,
                         IDC_08_BUTTON_NEW_ENTRY,
                         0};

DWORD g_tool_tips008[] = {
    LNG_TOOLTIP_COMMON_HELP_BUTTON, IDC_08_BUTTON_HELP, LNG_TOOLTIP_ADD_ITEMS_LIST_OF_AVAILABLE_ITEMS, IDC_08_LIST_SOURCE_ENTRYS, 0};

AddEntriesDialog::AddEntriesDialog(AbstractContainerPointer source, AbstractContainerPointer destination, CWnd* parent_window /*=NULL*/)
    : CEResizeDialog(AddEntriesDialog::IDD, parent_window) {
  SetWindowSettingsStructure(&Core()->GetWindowsSet()->add_entries_);
  //{{AFX_DATA_INIT(CEAddEntrysDlg)
  //}}AFX_DATA_INIT

  added_action_ = NULL;
  added_ = 0;
  duplicate_count_ = 0;
  source_ = source;
  destination_ = destination;
  tool_tips_ = g_tool_tips008;
}

void AddEntriesDialog::DoDataExchange(CDataExchange* data_exchange) {
  CEResizeDialog::DoDataExchange(data_exchange);
  //{{AFX_DATA_MAP(CEAddEntrysDlg)
  DDX_Control(data_exchange, IDC_08_BUTTON_HELP, button_help08_);
  DDX_Control(data_exchange, IDC_08_LIST_SOURCE_ENTRYS, list_ctrl_);
  //}}AFX_DATA_MAP
}

BEGIN_MESSAGE_MAP(AddEntriesDialog, CEResizeDialog)
//{{AFX_MSG_MAP(CEAddEntrysDlg)
ON_BN_CLICKED(IDC_08_BUTTON_NEW_ENTRY, &AddEntriesDialog::NewEntry)
ON_NOTIFY(NM_DBLCLK, IDC_08_LIST_SOURCE_ENTRYS, &AddEntriesDialog::OnDblClickList)
ON_BN_CLICKED(IDC_08_BUTTON_HELP, &AddEntriesDialog::OnButtonHelp)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL AddEntriesDialog::OnInitDialog() {
  CEResizeDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow(this, g_controls008);

  source_->AddListCtrlColumns(&list_ctrl_, TRUE);
  source_->AddItemsToListCtrl(&list_ctrl_);

  GetDlgItem(IDC_08_BUTTON_NEW_ENTRY)->EnableWindow(source_->GetUserAccess());

  button_help08_.SetIcon(IDI_ICON_HELP_SMALL);

  return TRUE;
}

void AddEntriesDialog::OnOK() {
  int item_index;
  POSITION pos = list_ctrl_.GetFirstSelectedItemPosition();
  if (pos != NULL) {
    while (pos) {
      item_index = list_ctrl_.GetNextSelectedItem(pos);
      CopyItem(item_index);
    }
    CEResizeDialog::OnOK();
  } else {
    Core()->GetLanguage()->Warning(LNG_MESSAGE_NO_ITEMS_SELECTED);
  }
}

BOOL AddEntriesDialog::CopyItem(int item_index) {
  BOOL result = FALSE;
  CString temporary_text, msg;
  EntryPointer entry;
  entry = reinterpret_cast<EntryPointer>(list_ctrl_.GetItemData(item_index));
  added_action_ = entry->GetNewCopy();
  destination_->AddEntry(added_action_);
  added_++;
  result = TRUE;
  return result;
}

void AddEntriesDialog::ReCalculateLayout() {
  int horizontal_offset, vertical_offset;
  GetNewOffset(horizontal_offset, vertical_offset);

  MoveSizeSize(IDC_08_LIST_SOURCE_ENTRYS, horizontal_offset, vertical_offset);
  MoveSizeTopWidth(IDC_08_STATIC_SEPARATOR, vertical_offset, horizontal_offset);
  MoveSizeLeft(IDC_08_BUTTON_HELP, horizontal_offset);
  MoveSizeTop(IDC_08_BUTTON_NEW_ENTRY, vertical_offset);
  MoveSizePos(IDOK, horizontal_offset, vertical_offset);
  MoveSizePos(IDCANCEL, horizontal_offset, vertical_offset);

  InvalidateAllControls();
}

void AddEntriesDialog::NewEntry() {
  //	mp_ceSource->AddNewEntry();
  //	mp_ceSource->AddItemsToListCtrl( &m_mfcListCtrl , TRUE );
}

void AddEntriesDialog::OnDblClickList(NMHDR* /*pNMHDR*/, LRESULT* result) {
  OnOK();
  *result = 0;
}

void AddEntriesDialog::OnButtonHelp() {
  ShellExecute(GetDesktopWindow()->m_hWnd,
               _T( "open" ),
               _T( "HH.EXE" ),
               _T( "ms-its:backuptime.chm::/html/add-actions.html" ),
               NULL,
               SW_SHOWDEFAULT);
}
