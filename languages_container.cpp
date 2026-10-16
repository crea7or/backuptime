// Document modified at : Thursday, March 25, 2010 2:04:20 AM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "languages_container.h"

#include "CEFile.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

LanguagesContainer::LanguagesContainer() {
  language_ = NULL;
}

LanguagesContainer::~LanguagesContainer() {
}

BOOL LanguagesContainer::GetLanguagesList() {
  BOOL result = FALSE;
  CString path;
  std::vector<CString> language_files;
  LanguagePointer selected_language;
  language_ = nullptr;
  languages_.clear();
  CEFile::GetFilesByMask(&language_files, _T( "Languages\\*.language" ));
  CEFile lng_file;
  for (int index = 0; index < language_files.size(); index++) {
    CEFile::GetCurrentFolder(&path);
    CEHelper::CompleteSlash(&path);
    path += _T( "Languages\\" );
    path += language_files[index];
    std::unique_ptr<Language> language(new Language(path));
    selected_language = language.get();
    if (selected_language->LoadLanguage()) {
      languages_.push_back(std::move(language));
      selected_language->UnloadLanguage();
      result = TRUE;
    }
  }
  return result;
}

BOOL LanguagesContainer::GetNames(std::vector<CString>* names) {
  BOOL result = FALSE;
  names->clear();
  LanguagePointer selected_language;
  for (size_t index = 0; index < languages_.size(); index++) {
    selected_language = languages_[index].get();
    names->push_back(selected_language->GetName());
    result = TRUE;
  }
  return result;
}

BOOL LanguagesContainer::ActivateLanguage(LPCWSTR language_name) {
  BOOL result = FALSE;
  LanguagePointer selected_language;
  for (size_t index = 0; index < languages_.size(); index++) {
    selected_language = languages_[index].get();
    if (selected_language->GetName().CompareNoCase(language_name) == 0) {
      language_ = selected_language;
      result = language_->LoadLanguage();
      break;
    }
  }
  return result;
}

void LanguagesContainer::PrintActiveLanguage() {
  CString text;
  GetString(LNG_LANGUAGE_ACTIVATED, &text);
  Core()->GetMessages()->AddMessage(text);
}

BOOL LanguagesContainer::OnInitControls(const CWnd* wnd_dlg, const LPDWORD control_bindings) {
  CWnd* wnd_ctrl;
  CString text;
  BYTE index = 0;
  DWORD language_id;
  while (control_bindings[index] > 0) {
    language_id = control_bindings[index];
    if (!language_->GetString(HIBYTE(language_id), LOBYTE(language_id), &text)) {
      return FALSE;
    }
    wnd_ctrl = wnd_dlg->GetDlgItem(control_bindings[index + 1]);
    wnd_ctrl->SetWindowText(text);
    index += 2;
  };
  return TRUE;
}

BOOL LanguagesContainer::OnInitWindow(CWnd* wnd_dlg, const LPDWORD control_bindings) {
  DWORD language_id;
  CString text;
  if (OnInitControls(wnd_dlg, control_bindings)) {
    language_id = control_bindings[0];
    if (language_->GetString(HIBYTE(language_id), LNG_CAPTION_LOW_KEY, &text)) {
      wnd_dlg->SetWindowText(text);
      return TRUE;
    }
  }
  return FALSE;
}

BOOL LanguagesContainer::GetString(const BYTE high, const BYTE low, CString* result) {
  return language_->GetString(high, low, result);
}

BOOL LanguagesContainer::GetCombobox(const BYTE high, CComboBox* combobox) {
  BOOL result = FALSE;
  std::vector<CString> arr;

  result = language_->GetArray(high, NULL, &arr);
  if (result && arr.size() > 0) {
    size_t size = arr.size();
    for (size_t index = 0; index < size; index++) {
      combobox->AddString(arr[index]);
    }
  }
  return result;
}

BOOL LanguagesContainer::GetArray(const BYTE high, std::vector<CString>* result_array) {
  return language_->GetArray(high, NULL, result_array);
}

BOOL LanguagesContainer::GetMenu(const BYTE high, CMenu* c_menu) {
  return language_->GetArray(high, c_menu, NULL);
}

BOOL LanguagesContainer::GetToolTip(const LPDWORD control_bindings, const DWORD id, TOOLINFO* tool_info) {
  BOOL result = FALSE;
  CString text;
  BYTE index = 0;
  DWORD language_id, control;
  while (control_bindings[index] > 0) {
    language_id = control_bindings[index];
    control = control_bindings[index + 1];
    if (control == id) {
      if (language_->GetString(HIBYTE(language_id), LOBYTE(language_id), &text)) {
        // MFC owns/frees this tooltip allocation after OnToolHitTest returns.
        tool_info->lpszText = LPWSTR(malloc((static_cast<size_t>(text.GetLength()) + 1) * sizeof(TCHAR)));
        if (!tool_info->lpszText)
          return FALSE;
        memset(tool_info->lpszText, 0, (text.GetLength() * sizeof(TCHAR)) + sizeof(TCHAR));
        memcpy(tool_info->lpszText, LPCWSTR(text), text.GetLength() * sizeof(TCHAR));
        result = TRUE;
      }
      break;
    }
    index += 2;
  };
  return result;
}

int LanguagesContainer::ShowMenu(const BYTE high, const CWnd* c_wnd, const LPPOINT point) {
  int selected = 0;
  HMENU menu;
  CMenu c_menu;
  menu = CreatePopupMenu();
  c_menu.Attach(menu);
  if (GetMenu(high, &c_menu)) {
    if (c_wnd == NULL) {
      c_wnd = AfxGetMainWnd();
    }
    POINT xy_point;
    GetCursorPos(&xy_point);
    SetForegroundWindow(c_wnd->m_hWnd);
    UpdateWindow(c_wnd->m_hWnd);
    if (point != 0) {
      xy_point.x = point->x;
      xy_point.y = point->y;
    }
    selected = TrackPopupMenuEx(menu, TPM_LEFTALIGN | TPM_TOPALIGN | TPM_RETURNCMD, xy_point.x, xy_point.y, c_wnd->m_hWnd, NULL);
  }
  c_menu.Detach();
  DestroyMenu(menu);
  return selected;
}

BOOL LanguagesContainer::Question(const BYTE low) {
  CString text;
  language_->GetString(LNG_GROUP_QUESTION, low, &text);
  return Question(text);
}

BOOL LanguagesContainer::Question(const BYTE low, LPCWSTR string) {
  CString text, temporary_text;
  language_->GetString(LNG_GROUP_QUESTION, low, &temporary_text);
  text.Format(temporary_text, string);
  return Question(text);
}

BOOL LanguagesContainer::Question(const BYTE low, const DWORD number) {
  CString text, temporary_text;
  language_->GetString(LNG_GROUP_QUESTION, low, &temporary_text);
  text.Format(temporary_text, number);
  return Question(text);
}

BOOL LanguagesContainer::Question(LPCWSTR string) {
  if (AfxMessageBox(string, MB_YESNO) == IDYES) {
    return TRUE;
  }
  return FALSE;
}

BOOL LanguagesContainer::Warning(const BYTE low) {
  CString text;
  language_->GetString(LNG_GROUP_MESSAGE, low, &text);
  return Warning(text);
}

BOOL LanguagesContainer::Warning(const BYTE low, LPCWSTR string) {
  CString text, temporary_text;
  language_->GetString(LNG_GROUP_MESSAGE, low, &temporary_text);
  text.Format(temporary_text, string);
  return Warning(text);
}

BOOL LanguagesContainer::Warning(const BYTE low, const DWORD number) {
  CString text, temporary_text;
  language_->GetString(LNG_GROUP_MESSAGE, low, &temporary_text);
  text.Format(temporary_text, number);
  return Warning(text);
}

BOOL LanguagesContainer::Warning(LPCWSTR string) {
  AfxMessageBox(string);
  return TRUE;
}
