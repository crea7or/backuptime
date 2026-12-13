#include "stdafx.h"
#include <gtest/gtest.h>

#include <string>

#include "dialog.h"

namespace {
class TrayDialog : public CEDialog {
 public:
  TrayDialog() : CEDialog(0) {}

  void OnButtonHelp() override {}

  std::wstring tooltip;
  int calls = 0;

 protected:
  BOOL SendTrayNotification(DWORD message, PNOTIFYICONDATA data) override {
    EXPECT_EQ(DWORD(NIM_MODIFY), message);
    tooltip = data->szTip;
    ++calls;
    return TRUE;
  }
};
}  // namespace

TEST(TrayTooltip, LongUnicodeTooltipIsTruncatedToTheNativeArrayCapacity) {
  TrayDialog dialog;
  NOTIFYICONDATA data = {};
  const size_t capacity = _countof(data.szTip);
  dialog.Tray(NIM_MODIFY, nullptr, std::wstring(capacity + 100, L'\u0416').c_str());
  ASSERT_EQ(1, dialog.calls);
  EXPECT_EQ(std::wstring(capacity - 1, L'\u0416'), dialog.tooltip);
}

TEST(TrayTooltip, EmptyAndShortTooltipsArePreserved) {
  TrayDialog dialog;
  dialog.Tray(NIM_MODIFY, nullptr, L"");
  EXPECT_TRUE(dialog.tooltip.empty());
  dialog.Tray(NIM_MODIFY, nullptr, L"backup \u0416");
  EXPECT_EQ(L"backup \u0416", dialog.tooltip);
  EXPECT_EQ(2, dialog.calls);
}
