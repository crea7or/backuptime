// Document modified at : Friday, October 25, 2013 5:41:01 AM , by user : Pavel Sokolov , from computer : XPDEVELOPMENT
#include "stdafx.h"

#include "action_copy.h"

#include "action_copy_dialog.h"
#include "items_container.h"


#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

ActionCopy::ActionCopy() : Action(TYPE_ACTION_COPY) {
  m_boolUnusedOption = FALSE;
  m_dword64CopiedFiles = 0;
  m_dword64NotCopiedFiles = 0;
  m_dword64CopiedSize = 0;
}

ActionCopy::~ActionCopy() {
}

ActionCopy::ActionCopy(const ActionCopy& actionObject)  // copy
{
  *this = actionObject;
}

ActionCopy& ActionCopy::operator=(const ActionCopy& actionObject) {
  Entry::operator=(actionObject);
  AdvancedFilter::operator=(actionObject);
  m_boolUnusedOption = actionObject.m_boolUnusedOption;
  verify_contents_ = actionObject.verify_contents_;
  allow_decrypted_ = actionObject.allow_decrypted_;
  m_dword64CopiedFiles = 0;
  m_dword64NotCopiedFiles = 0;
  m_dword64CopiedSize = 0;

  m_ceSourceFolders = actionObject.m_ceSourceFolders;
  m_ceDestinationFolders = actionObject.m_ceDestinationFolders;


  return *this;
}

bool ActionCopy::Save(picojson::object& entryObject) {
  if (!Action::Save(entryObject)) {
    return false;
  }
  if (!AdvancedFilter::Save(entryObject)) {
    return false;
  }

  if (!m_ceSourceFolders.Save(entryObject, "source_folders")) {
    return false;
  }
  if (!m_ceDestinationFolders.Save(entryObject, "destination_folders")) {
    return false;
  }
  entryObject["copy_verify_contents"] = picojson::value(verify_contents_ != FALSE);
  entryObject["copy_allow_decrypted_destination"] = picojson::value(allow_decrypted_ != FALSE);

  return true;
}

bool ActionCopy::Load(picojson::object& entryObject) {
  if (!picojson::ValidateEntryFields(entryObject))
    return false;
  if (!Action::Load(entryObject)) {
    return false;
  }
  if (!AdvancedFilter::Load(entryObject)) {
    return false;
  }

  if (!m_ceSourceFolders.Load(entryObject, "source_folders")) {
    return false;
  }
  if (!m_ceDestinationFolders.Load(entryObject, "destination_folders")) {
    return false;
  }
  verify_contents_ = picojson::getBool(entryObject, "copy_verify_contents", false);
  // Preserve the historical behavior only when loading an older saved action.
  allow_decrypted_ = picojson::getBool(entryObject, "copy_allow_decrypted_destination", true);

  return true;
}

LPENTRY ActionCopy::GetNewCopy() {
  LPACTIONCOPY entryPtr = new ActionCopy;
  *entryPtr = *this;
  return entryPtr;
}

BOOL ActionCopy::StartAction(const Job* job) {
  file_ops::Operation operation(job);
  if (!operation)
    return FALSE;
  BOOL result = TRUE;

  // time of the last backup
  FILETIME l_stCurrentFileTime;
  GetSystemTimeAsFileTime(&l_stCurrentFileTime);
  // time of the last backup

  // precalculate time of next backup
  CalculateFullBackup(&l_stCurrentFileTime);
  // precalculate time of next backup

  ItemsContainer sourceItems;
  ItemsContainer destinationItems;
  if (!sourceItems.AddFoldersContainer(GetSourceFolders(), TRUE) || !destinationItems.AddFoldersContainer(GetDestinationFolders(), FALSE)) {
    Core()->GetMessages()->AddMessage(L"Backup source or destination could not be resolved or enumerated safely.", MICON_ERROR);
    return FALSE;
  }
  if (!sourceItems.ValidateDestinations(&destinationItems)) {
    CString message;
    Core()->GetLanguage()->GetString(0x00, 0x36, &message);
    Core()->GetMessages()->AddMessage(message, MICON_ERROR);
    return FALSE;
  }

  CString l_csTemp, l_csMessage;
  LPITEMROOT itemRootPtr;

  int l_intRootsCount = destinationItems.GetSize();
  int l_intCount = sourceItems.GetSize();
  for (int l_intInd = 0; l_intInd < l_intRootsCount; l_intInd++) {
    itemRootPtr = destinationItems.GetAt(l_intInd);
    if (!itemRootPtr->IsReady() || !itemRootPtr->CreateLocaly(nullptr)) {
      result = FALSE;
      continue;
    }
    m_dword64CopiedFiles = 0;
    m_dword64NotCopiedFiles = 0;
    m_dword64CopiedSize = 0;

    for (int cnt = 0; cnt < l_intCount; cnt++) {
      if (!sourceItems.GetAt(cnt)->ActionCopy(itemRootPtr, this)) {
        // to prevent error reset with next success
        result = FALSE;
        if (itemRootPtr->IsAccessible() == FALSE) {
          CString l_csName;
          Core()->GetLanguage()->GetString(0, 0x30, &l_csTemp);
          itemRootPtr->GetPath(&l_csName);
          l_csMessage.Format(l_csTemp.GetString(), l_csName.GetString());
          Core()->GetMessages()->AddMessage(l_csMessage, MICON_ERROR);
          break;
        }
      }
    }

    CString l_csName, l_csSize;
    Core()->GetLanguage()->GetString(0, 0x31, &l_csTemp);
    itemRootPtr->GetPath(&l_csName);
    CEHelper::MakeBytesSizeString(&l_csSize, m_dword64CopiedSize);
    l_csMessage.Format(l_csTemp.GetString(), l_csName.GetString(), m_dword64CopiedFiles, m_dword64NotCopiedFiles);
    l_csMessage += _T(" ") + l_csSize;
    Core()->GetMessages()->AddMessage(l_csMessage, MICON_INFO);
  }

  result = result && !file_ops::Cancelled();
  if (result) {
    UpdateValues(&l_stCurrentFileTime);
  }

  return result;
}

BOOL ActionCopy::Edit(DWORD) {
  const ProgressBinding progress = CaptureProgress();
  ActionCopy draft(*this);
  if (RunCopyEditor(&draft) != IDOK)
    return FALSE;
  *this = draft;
  RestoreProgress(progress);
  return TRUE;
}

INT_PTR ActionCopy::RunCopyEditor(ActionCopy* draft) {
  ActionCopyDialog dialog(draft);
  return dialog.DoModal();
}
