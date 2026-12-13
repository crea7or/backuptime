#include "stdafx.h"

#include "settings_system.h"
#include "test_utils.h"

namespace {
class SystemSettingsTest : public TempFolderTest {
 protected:
  void SetUp() override {
    TempFolderTest::SetUp();
    auto* app = AfxGetApp();
    previous_profile_ = app->m_pszProfileName;
    previous_registry_ = app->m_pszRegistryKey;
    profile_ = Path(L"settings.ini");
    app->m_pszRegistryKey = nullptr;
    app->m_pszProfileName = profile_.c_str();
  }

  void TearDown() override {
    AfxGetApp()->m_pszProfileName = previous_profile_;
    AfxGetApp()->m_pszRegistryKey = previous_registry_;
    TempFolderTest::TearDown();
  }

 private:
  std::wstring profile_;
  LPCWSTR previous_profile_ = nullptr;
  LPCWSTR previous_registry_ = nullptr;
};
}  // namespace

TEST_F(SystemSettingsTest, BeeperIsOffBeforeSettingsAreLoaded) {
  CESettingsSystem settings;
  EXPECT_FALSE(settings.beepOnErrors);
  EXPECT_FALSE(settings.beepOnSpeaker);
}

TEST_F(SystemSettingsTest, MissingPreferencesKeepTheBeeperOff) {
  CESettingsSystem settings;
  ASSERT_TRUE(settings.LoadSettings());
  EXPECT_FALSE(settings.beepOnErrors);
  EXPECT_FALSE(settings.beepOnSpeaker);
}

TEST_F(SystemSettingsTest, ExplicitBeeperPreferencesArePreserved) {
  ASSERT_TRUE(AfxGetApp()->WriteProfileInt(L"System Settings", L"beepOnErrors", TRUE));
  ASSERT_TRUE(AfxGetApp()->WriteProfileInt(L"System Settings", L"beepOnSpeaker", TRUE));
  CESettingsSystem settings;
  ASSERT_TRUE(settings.LoadSettings());
  EXPECT_TRUE(settings.beepOnErrors);
  EXPECT_TRUE(settings.beepOnSpeaker);
  // No error is emitted while this local opt-in instance is alive.
}
