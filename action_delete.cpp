// Document modified at : Wednesday, February 07, 2007 01:11:36 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "action_delete.h"

#include "action_delete_dialog.h"
#include "items_container.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

ActionDelete::ActionDelete() : Action(TYPE_ACTION_DELETE) {
  m_dword64CopiedFiles = 0;
  m_dword64NotCopiedFiles = 0;
  m_dword64CopiedSize = 0;
  m_boolDeleteFolders = TRUE;
  m_boolDeleteReadOnly = TRUE;
}

ActionDelete::~ActionDelete() {
}

bool ActionDelete::Save(picojson::object& entryObject) {
  if (!Action::Save(entryObject)) {
    return false;
  }

  entryObject["delete_folders"] = picojson::value(m_boolDeleteFolders ? true : false);
  entryObject["delete_read_only"] = picojson::value(m_boolDeleteReadOnly ? true : false);

  if (!m_ceSourceFolders.Save(entryObject, "source_folders")) {
    return false;
  }

  return true;
}

bool ActionDelete::Load(picojson::object& entryObject) {
  if (!Action::Load(entryObject)) {
    return false;
  }

  m_boolDeleteFolders = (BOOL)picojson::getBool(entryObject, "delete_folders", false);
  m_boolDeleteReadOnly = (BOOL)picojson::getBool(entryObject, "delete_read_only", false);

  if (!m_ceSourceFolders.Load(entryObject, "source_folders")) {
    return false;
  }

  return true;
}

LPENTRY ActionDelete::GetNewCopy() {
  LPACTIONDELETE entryPtr = new ActionDelete;
  *entryPtr = *this;
  return entryPtr;
}

BOOL ActionDelete::StartAction(const Job* job) {
  file_ops::Operation operation(job);
  if (!operation)
    return FALSE;
  BOOL result = TRUE;
  ItemsContainer l_ceItemsContainerSrc;
  if (!l_ceItemsContainerSrc.AddFoldersContainer(GetSourceFolders())) {
    Core()->GetMessages()->AddMessage(L"Delete source could not be resolved or enumerated safely.", MICON_ERROR);
    return FALSE;
  }
  LPITEMROOT itemRootPtr;
  int l_intCount = l_ceItemsContainerSrc.GetSize();
  for (int cnt = 0; cnt < l_intCount; cnt++) {
    itemRootPtr = l_ceItemsContainerSrc.GetAt(cnt);

    m_dword64CopiedFiles = 0;
    m_dword64NotCopiedFiles = 0;
    m_dword64CopiedSize = 0;

    if (!itemRootPtr->RemoveItemsLocaly(TYPE_ITEM_FILE, m_boolDeleteReadOnly, this)) {
      result = FALSE;
    }

    CString l_csTemp, l_csMessage, l_csName, l_csSize;
    Core()->GetLanguage()->GetString(0, 0x34, &l_csTemp);
    itemRootPtr->GetPath(&l_csName);
    CEHelper::MakeBytesSizeString(&l_csSize, m_dword64CopiedSize);
    l_csMessage.Format(l_csTemp.GetString(), l_csName.GetString(), m_dword64CopiedFiles, m_dword64NotCopiedFiles);
    l_csMessage += _T( " " ) + l_csSize;
    Core()->GetMessages()->AddMessage(l_csMessage, MICON_INFO);

    if (!result) {
      return FALSE;
    }

    if (m_boolDeleteFolders) {
      if (!itemRootPtr->RemoveItemsLocaly(TYPE_ITEM_FOLDER, m_boolDeleteReadOnly, this)) {
        return FALSE;
      }
    }
  }
  return result && !file_ops::Cancelled();
}

BOOL ActionDelete::Edit(DWORD) {
  ActionDelete draft;
  draft = *this;
  if (RunDeleteEditor(&draft) != IDOK)
    return FALSE;
  *this = draft;
  return TRUE;
}

INT_PTR ActionDelete::RunDeleteEditor(ActionDelete* draft) {
  ActionDeleteDialog dialog(draft);
  return dialog.DoModal();
}
