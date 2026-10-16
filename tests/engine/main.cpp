#include "stdafx.h"

#include "fixture_adapter.h"
void RunNativeSafetyTests();
void RunEngineJobTests();

int main() {
  std::cout << std::unitbuf;
  try {
    RunNativeSafetyTests();
    RunEngineJobTests();
    return 0;
  } catch (const std::exception& error) {
    const auto diagnostic = file_ops::GetFailureDiagnostic();
    std::cerr << "engine regression failed: " << error.what() << "\n";
    if (diagnostic.stage)
      std::wcerr << diagnostic.stage << L" win32 " << diagnostic.error << L" path " << diagnostic.path << L"\n";
    return 1;
  }
}
