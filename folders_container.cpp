// Document modified at : Sunday, December 01, 2002 03:28:02 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"
#include "folders_container.h"
#include "logging.h"
#include "folder_dialog.h"
#include "folder_custom.h"
#include "folder_dynamic.h"
#include "folder_dynamic_dialog.h"
#include "folder_custom_dialog.h"

FoldersContainer::FoldersContainer()
{}

FoldersContainer::~FoldersContainer()
{}

LPENTRY FoldersContainer::GetNew( const TYPE_ENTRY entryType )
{
  LPENTRY entryPtr = NULL;
  switch ( entryType )
  {
    case TYPE_FOLDER:
      entryPtr = new FilesFolder;
      break;
    case TYPE_FOLDER_DYNAMIC:
      entryPtr = new FolderDynamic;
      break;
    case TYPE_FOLDER_CUSTOM:
      entryPtr = new FolderCustom;
      break;
  }
  LPFOLDER folderPtr = dynamic_cast< LPFOLDER >( entryPtr );
  if ( folderPtr != NULL )
  {
    folderPtr->SetGitIgnoreAvailable( gitIgnoreAvailable );
  }
  return entryPtr;
}

void FoldersContainer::SetGitIgnoreAvailable( bool available )
{
  gitIgnoreAvailable = available;
  for ( int index = 0; index < GetEntriesCount(); ++index )
  {
    LPFOLDER folderPtr = dynamic_cast< LPFOLDER >( GetEntry( index ));
    if ( folderPtr != NULL )
    {
      folderPtr->SetGitIgnoreAvailable( available );
    }
  }
}

void FoldersContainer::AddListCtrlColumns( LPELISTCTRL listCtrlPtr, const BOOL )
{
  AbstractContainer::AddListCtrlColumns( listCtrlPtr );

  int l_intListCtrlSize, l_intWidth;
  CRect l_mfcRect;
  listCtrlPtr->GetClientRect( l_mfcRect );
  l_intWidth = l_mfcRect.Width();
  l_intListCtrlSize = l_intWidth / 5;

  CString l_csString;
  LVCOLUMN l_stColumn;
  l_stColumn.mask = LVCF_TEXT | LVCF_WIDTH;
  l_stColumn.cx = l_intListCtrlSize * 3;
  Core()->GetLanguage()->GetString( 0x85, 0x00, &l_csString );
  l_stColumn.pszText = LPWSTR( LPCWSTR( l_csString ));
  listCtrlPtr->InsertColumn( 0, &l_stColumn );

  l_stColumn.cx = l_intListCtrlSize;
  Core()->GetLanguage()->GetString( 0x85, 0x01, &l_csString );
  l_stColumn.pszText = LPWSTR( LPCWSTR( l_csString ));
  listCtrlPtr->InsertColumn( 1, &l_stColumn );

  l_stColumn.cx = l_mfcRect.Width() - ( l_intListCtrlSize * 4 );
  Core()->GetLanguage()->GetString( 0x85, 0x02, &l_csString );
  l_stColumn.pszText = LPWSTR( LPCWSTR( l_csString ));
  listCtrlPtr->InsertColumn( 2, &l_stColumn );

  SetColumnsWidth( listCtrlPtr, l_intWidth );
}

void FoldersContainer::SetColumnsWidth( LPELISTCTRL listCtrlPtr, int l_intWidth )
{
  int l_intListCtrlSize, l_intNewWidth;
  l_intNewWidth = l_intWidth - 64;
  l_intListCtrlSize = l_intNewWidth / 4;
  listCtrlPtr->SetColumnWidth( 0, ( l_intListCtrlSize * 3 ));
  listCtrlPtr->SetColumnWidth( 1, ( l_intNewWidth - ( l_intListCtrlSize * 3 )));
  listCtrlPtr->SetColumnWidth( 2, 64 );
}

void FoldersContainer::SetEventData( const EVENT_RESULT& value )
{
  LPENTRY entryPtr;
  LPFOLDERCUSTOM folderPtr;
  entryPtr = GetFirstEntry();
  while ( entryPtr != NULL )
  {
    folderPtr = dynamic_cast< LPFOLDERCUSTOM >( entryPtr );
    if ( folderPtr != NULL )
    {
      folderPtr->SetEventData( value );
    }
    entryPtr = GetNextEntry();
  }
}

void FoldersContainer::ContextMenu( const LPELISTCTRL listCtrlPtr, CWnd* mfcWndPtr )
{
  LPFOLDER lp_ceFolder = dynamic_cast< LPFOLDER >( GetEntryFromList( listCtrlPtr ));
  CMenu mfcMenu;
  mfcMenu.CreatePopupMenu();
  POINT l_stPoint;
  RECT l_stRect;
  GetCursorPos( &l_stPoint );
  if ( lp_ceFolder != NULL )
  {
    l_stPoint.y = 0;
    listCtrlPtr->GetWindowRect( &l_stRect );
    l_stPoint.y = l_stRect.top;
    listCtrlPtr->GetItemRect( lp_ceFolder->GetListItem(), &l_stRect, LVIR_LABEL );
    l_stPoint.y += l_stRect.bottom + 1;
  }

  if ( Core()->GetLanguage()->GetMenu( 0xF3, &mfcMenu ))
  {
    CString l_csText;
    if ( lp_ceFolder == NULL )
    {
      mfcMenu.EnableMenuItem( 4, MF_GRAYED );
      mfcMenu.EnableMenuItem( 6, MF_GRAYED );
      mfcMenu.EnableMenuItem( 7, MF_GRAYED );
      mfcMenu.EnableMenuItem( 9, MF_GRAYED );
    }
    else
    {
      if ( lp_ceFolder->GetType() == TYPE_FOLDER )
      {
        mfcMenu.EnableMenuItem( 7, MF_GRAYED );
      }
    }
    mfcWndPtr->SetForegroundWindow();
    int l_intSelected = TrackPopupMenuEx( mfcMenu.GetSafeHmenu(), TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD, l_stPoint.x, l_stPoint.y, mfcWndPtr->GetSafeHwnd(), NULL );
    if ( l_intSelected )
    {
      switch ( l_intSelected )
      {
        case 1:
          AddNew( TYPE_FOLDER, 0, listCtrlPtr );
          break;
        case 2:
          AddNew( TYPE_FOLDER_CUSTOM, 1, listCtrlPtr );
          break;
        case 3:
          AddNew( TYPE_FOLDER_DYNAMIC, 1, listCtrlPtr );
          break;
        case 4:
          AddNewCopy( lp_ceFolder, listCtrlPtr );
          break;
        case 6:
          EditEntry( listCtrlPtr, 0 );
          break;
        case 7:
          EditEntry( listCtrlPtr, 1 );
          break;
        case 9:
          DeleteEntryPlus( listCtrlPtr );
          break;
      }
    }
  }
}

void FoldersContainer::LogFolders( LPCWSTR role )
{
  if ( GetEntriesCount() == 0 )
  {
    Logging::Warning( L"%s: no folders selected.", role );
  }
  for ( int index = 0; index < GetEntriesCount(); ++index )
  {
    LPFOLDER folder = dynamic_cast< LPFOLDER >( GetEntry( index ));
    if ( folder == NULL )
    {
      continue;
    }
    LPFILTERSCONTAINER filters = folder->GetFilters();
    CString flags;
    if ( filters->GetFlags()->GetFlag( enFILTERS_SYSTEM ))
    {
      flags += L", system";
    }
    if ( filters->GetFlags()->GetFlag( enFILTERS_HIDDEN ))
    {
      flags += L", hidden";
    }
    if ( filters->GetFlags()->GetFlag( enFILTERS_SYMLINK ))
    {
      flags += L", symlinks";
    }
    if ( filters->GetFlags()->GetFlag( enFILTERS_FOLDERS ))
    {
      flags += L", names on folders";
    }
    Logging::Info( L"%s: %s (subfolders: %s, only the content: %s, %s filters: %d%s, .gitignore: %s)", role, folder->GetAlias(),
                   Logging::YesNo( folder->GetSubFolders()), Logging::YesNo( folder->GetContent()),
                   filters->GetModeBool() ? L"include" : L"exclude", filters->GetEntriesCount(), flags.GetString(),
                   Logging::YesNo( filters->GetRespectGitIgnore()));
  }
}
