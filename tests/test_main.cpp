#include "stdafx.h"

#include <gtest/gtest.h>

// Stands in for the application's CWinApp (backup.cpp is not linked into the tests).
CWinApp theApp;

namespace {
// Loads the language files copied next to the executable, as the application does
// from its own folder, so code under test can format its messages.
bool LoadLanguage() {
  wchar_t path[MAX_PATH];
  const DWORD length = GetModuleFileName(nullptr, path, MAX_PATH);
  if (length == 0 || length >= MAX_PATH || !PathRemoveFileSpec(path) || !SetCurrentDirectory(path)) {
    return false;
  }
  CStringArray names;
  return Core()->GetLanguage()->GetLanguagesList() && Core()->GetLanguage()->GetNames(&names) &&
         Core()->GetLanguage()->ActivateLanguage(L"English");
}
}  // namespace

int wmain(int argc, wchar_t** argv) {
  if (!AfxWinInit(GetModuleHandle(nullptr), nullptr, GetCommandLine(), 0)) {
    fwprintf(stderr, L"MFC initialization failed\n");
    return 2;
  }
  ::testing::InitGoogleTest(&argc, argv);
  NewCore();
  if (!LoadLanguage()) {
    fwprintf(stderr, L"Languages\\English.language was not found next to the test executable\n");
    return 2;
  }
  const int result = RUN_ALL_TESTS();
  DeleteCore();
  return result;
}
