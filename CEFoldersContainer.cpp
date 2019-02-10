// Document modified at : Sunday, December 01, 2002 03:28:02 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEFoldersContainer.cpp: implementation of the CEFoldersContainer class.
#include "stdafx.h"
#include "CEFoldersContainer.h"
#include "CEFolderDlg.h"
#include "CEFolderDynamicDlg.h"
#include "CEFolderCustomDlg.h"

CEFoldersContainer::CEFoldersContainer()
{}

CEFoldersContainer::~CEFoldersContainer()
{}

LPENTRY CEFoldersContainer::GetNew( const TYPE_ENTRY entryType )
{
  LPENTRY entryPtr = NULL;
  switch ( entryType )
  {
    case TYPE_FOLDER:
      entryPtr = new CEFolder;
      break;
    case TYPE_FOLDER_DYNAMIC:
      entryPtr = new CEFolderDynamic;
      break;
    case TYPE_FOLDER_CUSTOM:
      entryPtr = new CEFolderCustom;
      break;
  }
  return entryPtr;
}

CEFoldersContainer& CEFoldersContainer::operator=( const CEFoldersContainer& l_ceContainer )
{
  AbstractContainer::operator =( l_ceContainer );
  return *this;
}

CEFoldersContainer::CEFoldersContainer( const CEFoldersContainer& l_ceContainer )
{
  *this = l_ceContainer;
}

void CEFoldersContainer::AddListCtrlColumns( LPELISTCTRL llstCtrlPtr, const BOOL )
{
  AbstractContainer::AddListCtrlColumns( llstCtrlPtr );

  int l_intListCtrlSize, l_intWidth;
  CRect l_mfcRect;
  llstCtrlPtr->GetClientRect( l_mfcRect );
  l_intWidth = l_mfcRect.Width();
  l_intListCtrlSize = l_intWidth / 5;

  CString l_csString;
  LVCOLUMN l_stColumn;
  l_stColumn.mask = LVCF_TEXT | LVCF_WIDTH;
  l_stColumn.cx = l_intListCtrlSize * 3;
  Core()->GetLanguage()->GetString( 0x85, 0x00, &l_csString );
  l_stColumn.pszText = LPTSTR( LPCTSTR( l_csString ));
  llstCtrlPtr->InsertColumn( 0, &l_stColumn );

  l_stColumn.cx = l_intListCtrlSize;
  Core()->GetLanguage()->GetString( 0x85, 0x01, &l_csString );
  l_stColumn.pszText = LPTSTR( LPCTSTR( l_csString ));
  llstCtrlPtr->InsertColumn( 1, &l_stColumn );

  l_stColumn.cx = l_mfcRect.Width() - ( l_intListCtrlSize * 4 );
  Core()->GetLanguage()->GetString( 0x85, 0x02, &l_csString );
  l_stColumn.pszText = LPTSTR( LPCTSTR( l_csString ));
  llstCtrlPtr->InsertColumn( 2, &l_stColumn );

  SetColumnsWidth( llstCtrlPtr, l_intWidth );
}

void CEFoldersContainer::SetColumnsWidth( LPELISTCTRL llstCtrlPtr, int l_intWidth )
{
  int l_intListCtrlSize, l_intNewWidth;
  l_intNewWidth = l_intWidth - 64;
  l_intListCtrlSize = l_intNewWidth / 4;
  llstCtrlPtr->SetColumnWidth( 0, ( l_intListCtrlSize * 3 ));
  llstCtrlPtr->SetColumnWidth( 1, ( l_intNewWidth - ( l_intListCtrlSize * 3 )));
  llstCtrlPtr->SetColumnWidth( 2, 64 );
}

void CEFoldersContainer::ContextMenu( const LPELISTCTRL llstCtrlPtr, CWnd* lp_mfcWnd )
{
  LPFOLDER lp_ceFolder = dynamic_cast< LPFOLDER >( GetEntryFromList( llstCtrlPtr ));
  CMenu l_mfcMenu;
  l_mfcMenu.CreatePopupMenu();
  POINT l_stPoint;
  RECT l_stRect;
  GetCursorPos( &l_stPoint );
  if ( lp_ceFolder != NULL )
  {
    l_stPoint.y = 0;
    llstCtrlPtr->GetWindowRect( &l_stRect );
    l_stPoint.y = l_stRect.top;
    llstCtrlPtr->GetItemRect( lp_ceFolder->GetListItem(), &l_stRect, LVIR_LABEL );
    l_stPoint.y += l_stRect.bottom + 1;
  }
  if ( Core()->GetLanguage()->GetMenu( 0xF3, &l_mfcMenu ))
  {
    CString l_csText;
    if ( lp_ceFolder == NULL )
    {
      l_mfcMenu.EnableMenuItem( 4, MF_GRAYED );
      l_mfcMenu.EnableMenuItem( 6, MF_GRAYED );
      l_mfcMenu.EnableMenuItem( 7, MF_GRAYED );
      l_mfcMenu.EnableMenuItem( 9, MF_GRAYED );
    }
    else
    {
      if ( lp_ceFolder->GetType() == TYPE_FOLDER )
      {
        l_mfcMenu.EnableMenuItem( 7, MF_GRAYED );
      }
    }
    lp_mfcWnd->SetForegroundWindow();
    int l_intSelected = TrackPopupMenuEx( l_mfcMenu.GetSafeHmenu(), TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD, l_stPoint.x, l_stPoint.y, lp_mfcWnd->GetSafeHwnd(), NULL );
    if ( l_intSelected )
    {
      switch ( l_intSelected )
      {
        case 1:
          AddNew( TYPE_FOLDER, 0, llstCtrlPtr );
          break;
        case 2:
          AddNew( TYPE_FOLDER_CUSTOM, 1, llstCtrlPtr );
          break;
        case 3:
          AddNew( TYPE_FOLDER_DYNAMIC, 1, llstCtrlPtr );
          break;
        case 4:
          AddNewCopy( lp_ceFolder, llstCtrlPtr );
          break;
        case 6:
          EditEntry( llstCtrlPtr, 0 );
          break;
        case 7:
          EditEntry( llstCtrlPtr, 1 );
          break;
        case 9:
          DeleteEntryPlus( llstCtrlPtr );
          break;
      }
    }
  }
}
