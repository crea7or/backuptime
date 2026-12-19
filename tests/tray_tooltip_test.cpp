#include "stdafx.h"
#include <gtest/gtest.h>

#include <string>
#include <vector>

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

// Has a real (hidden) window, so messages go through the message map.
class TrayWindow : public CEDialog {
 public:
  struct Notification {
    DWORD message;
    HICON icon;
    std::wstring tooltip;
  };

  TrayWindow() : CEDialog(0) {}
  ~TrayWindow() override { DestroyWindow(); }

  bool Create() {
    return CreateEx(0, AfxRegisterWndClass(0), L"", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr) != FALSE;
  }
  void OnButtonHelp() override {}

  std::vector<Notification> notifications;

 protected:
  BOOL SendTrayNotification(DWORD message, PNOTIFYICONDATA data) override {
    notifications.push_back({message, data->hIcon, data->szTip});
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

TEST(TrayIcon, TaskbarCreatedDeletesAndAddsTheCurrentIcon) {
  TrayWindow dialog;
  ASSERT_TRUE(dialog.Create());
  const HICON idle = LoadIcon(nullptr, IDI_APPLICATION);
  const HICON busy = LoadIcon(nullptr, IDI_WARNING);
  dialog.Tray(NIM_ADD, idle, L"idle");
  dialog.Tray(NIM_MODIFY, busy, L"busy");
  dialog.notifications.clear();

  dialog.SendMessage(RegisterWindowMessage(L"TaskbarCreated"));

  ASSERT_EQ(2u, dialog.notifications.size());
  EXPECT_EQ(DWORD(NIM_DELETE), dialog.notifications[0].message);
  EXPECT_EQ(DWORD(NIM_ADD), dialog.notifications[1].message);
  EXPECT_EQ(busy, dialog.notifications[1].icon);
  EXPECT_EQ(L"busy", dialog.notifications[1].tooltip);
}

TEST(TrayIcon, TaskbarCreatedDoesNotAddAnIconThatIsTurnedOff) {
  TrayWindow dialog;
  ASSERT_TRUE(dialog.Create());
  const UINT taskbarCreated = RegisterWindowMessage(L"TaskbarCreated");
  dialog.SendMessage(taskbarCreated);
  EXPECT_TRUE(dialog.notifications.empty());

  dialog.Tray(NIM_ADD, nullptr, L"icon");
  dialog.Tray(NIM_DELETE, nullptr, L"icon");
  dialog.notifications.clear();
  dialog.SendMessage(taskbarCreated);
  EXPECT_TRUE(dialog.notifications.empty());
}
