// Document modified at : Friday, October 25, 2013 5:41:01 AM , by user : Pavel Sokolov , from computer : XPDEVELOPMENT
#include "stdafx.h"

#include "action_copy.h"

#include "action_copy_dialog.h"
#include "items_container.h"

namespace {
bool PreflightCopy(ItemsContainer* sources, ItemsContainer* targets) {
  for (int i = 0; i < sources->GetSize(); ++i) {
    ItemRoot* source = sources->GetAt(i);
    const std::wstring& selected = source->GetSelectedPath();
    const DWORD attributes = GetFileAttributes(selected.c_str());
    if (attributes == INVALID_FILE_ATTRIBUTES) {
      return false;
    }
    for (int j = 0; j < targets->GetSize(); ++j) {
      ItemRoot* target = targets->GetAt(j);
      std::wstring destination, source_name, target_name;
      if (!file_ops::OrdinaryPath(target->GetName(), &destination) || !file_ops::ResolveGuarded(destination, target, &target_name)) {
        return false;
      }
      if (attributes & FILE_ATTRIBUTE_DIRECTORY) {
        if (!file_ops::ResolveGuarded(selected, source, &source_name) || !file_ops::DisjointDirectories(selected, destination) ||
            file_ops::Within(source_name, target_name) || file_ops::Within(target_name, source_name)) {
          return false;
        }
      } else {
        std::wstring parent;
        BY_HANDLE_FILE_INFORMATION source_parent = {}, target_parent = {};
        if (!file_ops::Parent(selected, &parent) || !file_ops::ResolveGuarded(parent, source, &source_name) ||
            !file_ops::ReadIdentity(parent, &source_parent)) {
          return false;
        }
        // A selected file maps to its own name in the target. Equal parent
        // identities include aliases which would replace that source name.
        if (source_name == target_name ||
            (file_ops::ReadIdentity(destination, &target_parent) && file_ops::SameFile(source_parent, target_parent))) {
          return false;
        }
      }
    }
  }
  return true;
}
}  // namespace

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

  return true;
}

bool ActionCopy::Load(picojson::object& entryObject) {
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

  return true;
}

LPENTRY ActionCopy::GetNewCopy() {
  LPACTIONCOPY entryPtr = new ActionCopy;
  *entryPtr = *this;
  return entryPtr;
}

BOOL ActionCopy::StartAction(const Job*) {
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
  if (!PreflightCopy(&sourceItems, &destinationItems)) {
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

  if (result) {
    UpdateValues(&l_stCurrentFileTime);
  }

  return result;
}

BOOL ActionCopy::Edit(DWORD) {
  BOOL result = FALSE;
  ActionCopyDialog l_mfcDialog(this);
  if (l_mfcDialog.DoModal() == IDOK) {
    result = TRUE;
  }
  return result;
}
