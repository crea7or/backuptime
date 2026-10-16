// Document modified at : Thursday, October 11, 2018 2:45:10 AM , by user : Pavel , from computer : CREA7OR
#pragma once

#include <memory>
#include <vector>

#include "language.h"

class LanguagesContainer {
 public:

  LanguagesContainer();
  ~LanguagesContainer();

  BOOL GetLanguagesList();
  BOOL GetNames(std::vector<CString>* names);
  BOOL ActivateLanguage(LPCWSTR language_name);
  void PrintActiveLanguage();
  BOOL OnInitControls(const CWnd* wnd_dlg, const LPDWORD control_bindings);
  BOOL OnInitWindow(CWnd* wnd_dlg, const LPDWORD control_bindings);
  BOOL GetCombobox(const BYTE high, CComboBox* combobox);
  BOOL GetString(const BYTE high, const BYTE low, CString* result);

  BOOL GetString(WORD id, CString* result) {
    return GetString(HIBYTE(id), LOBYTE(id), result);
  }

  BOOL GetArray(const BYTE high, std::vector<CString>* result_array);
  BOOL GetMenu(const BYTE high, CMenu* c_menu);
  int ShowMenu(const BYTE high, const CWnd* c_wnd = NULL, const LPPOINT point = NULL);
  BOOL Question(LPCWSTR string);
  BOOL Question(const BYTE low);
  BOOL Question(const BYTE low, LPCWSTR string);
  BOOL Question(const BYTE low, const DWORD number);
  BOOL Warning(const BYTE low);
  BOOL Warning(const BYTE low, LPCWSTR string);
  BOOL Warning(const BYTE low, const DWORD number);
  BOOL Warning(LPCWSTR string);
  BOOL GetToolTip(const LPDWORD control_bindings, const DWORD id, TOOLINFO* tool_info);

 private:

  LanguagePointer language_;
  std::vector<std::unique_ptr<Language>> languages_;
};

using LanguagesContainerPointer = LanguagesContainer*;
