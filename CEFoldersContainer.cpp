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

LPENTRY CEFoldersContainer::GetNew( const TYPE_ENTRY l_enType )
{
  LPENTRY lp_ceEntry = NULL;
  switch ( l_enType )
  {
    case TYPE_FOLDER:
      lp_ceEntry = new CEFolder;
      break;
    case TYPE_FOLDER_DYNAMIC:
      lp_ceEntry = new CEFolderDynamic;
      break;
    case TYPE_FOLDER_CUSTOM:
      lp_ceEntry = new CEFolderCustom;
      break;

      //	case TYPE_FTP_FOLDER_DYNAMIC:
      //		lp_ceEntry = new CEFtpFolderDynamic;
      //		break;
      //	case TYPE_FTP_FOLDER:
      //		lp_ceEntry = new CEFtpFolder;
      //		break;
  }
  return lp_ceEntry;
}

CEFoldersContainer& CEFoldersContainer::operator=( const CEFoldersContainer& l_ceContainer )
{
  CEAbstractContainer::operator =( l_ceContainer );
  return *this;
}

CEFoldersContainer::CEFoldersContainer( const CEFoldersContainer &l_ceContainer )
{
  *this = l_ceContainer;
}

void CEFoldersContainer::AddListCtrlColumns( CEListCtrl* lp_ceListCtrl, const BOOL /*l_boolTwoColumns*/ )
{
  CEAbstractContainer::AddListCtrlColumns( lp_ceListCtrl );

  int l_intListCtrlSize, l_intWidth;
  CRect l_mfcRect;
  lp_ceListCtrl->GetClientRect( l_mfcRect );
  l_intWidth = l_mfcRect.Width();
  l_intListCtrlSize = l_intWidth / 5;

  CString l_csString;
  LVCOLUMN l_stColumn;
  l_stColumn.mask = LVCF_TEXT | LVCF_WIDTH;
  l_stColumn.cx = l_intListCtrlSize * 3;
  Core()->GetLanguage()->GetString( 0x85, 0x00, &l_csString );
  l_stColumn.pszText = LPTSTR( LPCTSTR( l_csString ));
  lp_ceListCtrl->InsertColumn( 0, &l_stColumn );

  l_stColumn.cx = l_intListCtrlSize;
  Core()->GetLanguage()->GetString( 0x85, 0x01, &l_csString );
  l_stColumn.pszText = LPTSTR( LPCTSTR( l_csString ));
  lp_ceListCtrl->InsertColumn( 1, &l_stColumn );

  l_stColumn.cx = l_mfcRect.Width() - ( l_intListCtrlSize * 4 );
  Core()->GetLanguage()->GetString( 0x85, 0x02, &l_csString );
  l_stColumn.pszText = LPTSTR( LPCTSTR( l_csString ));
  lp_ceListCtrl->InsertColumn( 2, &l_stColumn );

  SetColumnsWidth( lp_ceListCtrl, l_intWidth );
}

void CEFoldersContainer::SetColumnsWidth( LPELISTCTRL lp_ceListCtrl, int l_intWidth )
{
  int l_intListCtrlSize, l_intNewWidth;
  l_intNewWidth = l_intWidth - 64;
  l_intListCtrlSize = l_intNewWidth / 4;
  lp_ceListCtrl->SetColumnWidth( 0, ( l_intListCtrlSize * 3 ));
  lp_ceListCtrl->SetColumnWidth( 1, ( l_intNewWidth - ( l_intListCtrlSize * 3 )));
  lp_ceListCtrl->SetColumnWidth( 2, 64 );

}


/*
int CEFoldersContainer::AddNew( const TYPE_ENTRY l_enType ,const DWORD l_dwordValue , const LPELISTCTRL lp_ceListCtrl )
{
  int l_intReturn = -1;
  if ( l_enType == TYPE_FOLDER )
  {
    CString l_csFolder;
    if ( CEFile::PickTheFolder( AfxGetMainWnd() , &l_csFolder ))
    {
      int l_intLength = l_csFolder.GetLength();
      if (( l_intLength > 1 ) && ( l_intLength < MAX_PATH ))
      {
        if ( SearchBy( l_csFolder ) == -1 )
        {
          l_intReturn = AddAndList( new CEFolder( l_csFolder ) , lp_ceListCtrl );
        }
      }
    }
  }
  else
  {
    l_intReturn = CEAbstractContainer::AddNew( l_enType ,l_dwordValue, lp_ceListCtrl );
  }
  return l_intReturn;
}*/

void CEFoldersContainer::ContextMenu( const LPELISTCTRL lp_ceListCtrl, CWnd* lp_mfcWnd )
{
  LPFOLDER lp_ceFolder = dynamic_cast< LPFOLDER >( GetEntryFromList( lp_ceListCtrl ));
  CMenu l_mfcMenu;
  l_mfcMenu.CreatePopupMenu();
  POINT l_stPoint;
  RECT l_stRect;
  GetCursorPos( &l_stPoint );
  if ( lp_ceFolder != NULL )
  {
    l_stPoint.y = 0;
    lp_ceListCtrl->GetWindowRect( &l_stRect );
    l_stPoint.y = l_stRect.top;
    lp_ceListCtrl->GetItemRect( lp_ceFolder->GetListItem(), &l_stRect, LVIR_LABEL );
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
          AddNew( TYPE_FOLDER, 0, lp_ceListCtrl );
          break;
        case 2:
          AddNew( TYPE_FOLDER_CUSTOM, 1, lp_ceListCtrl );
          break;
        case 3:
          AddNew( TYPE_FOLDER_DYNAMIC, 1, lp_ceListCtrl );
          break;
        case 4:
          AddNewCopy( lp_ceFolder, lp_ceListCtrl );
          break;
        case 6:
          EditEntry( lp_ceListCtrl, 0 );
          break;
        case 7:
          EditEntry( lp_ceListCtrl, 1 );
          break;
        case 9:
          DeleteEntryPlus( lp_ceListCtrl );
          break;
      }
    }
  }
  /*
  F3,01. Add Folder
  F3,02. Add Custom Folder
  F3,03. Add Dynamic Folder
  F3,04. Add copy of Folder
  F3,05. %
  F3,06. Folder settigns
  F3,07. Custom settings
  F3,08. Dynamic settigns
  F3,09. %
  F3,0A. Delete Folder
  */
}