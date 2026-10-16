// Document modified at : Wednesday, February 07, 2007 01:11:36 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "action_delete.h"

#include "items_container.h"
#include "ui/native_adapters.h"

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
  m_dword64CopiedFiles = 0;
  m_dword64NotCopiedFiles = 0;
  m_dword64CopiedSize = 0;
  const BOOL success =
      backup::engine::DeleteFiles(this, NativeFolders(GetSourceFolders()), m_boolDeleteFolders, m_boolDeleteReadOnly) ? TRUE : FALSE;
  if (!success)
    ReportFailure(L"");
  return success && !file_ops::Cancelled();
}
