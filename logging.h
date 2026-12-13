#pragma once

// Messages for the application log (the Messages tab and messages.json). Thread safe;
// jobs log from their own threads. New diagnostics are English until translated.
namespace Logging
{
  void Info( LPCWSTR format, ... );
  void Warning( LPCWSTR format, ... );
  void Error( LPCWSTR format, ... );

  // Per file and per rule detail, only with "Include successful operations in log"
  bool DetailsEnabled();
  void Detail( LPCWSTR format, ... );

  // "Access is denied. (error 5)"; the code defaults to GetLastError()
  CString WindowsError( DWORD code );
  CString LastWindowsError();

  // "yes" or "no", for option summaries
  LPCWSTR YesNo( BOOL value );
}
