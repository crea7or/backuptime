#include "stdafx.h"

#include "action_execute.h"
#include "action_pause.h"
#include "action_play_sound.h"
#include "action_power.h"
#include "actions_container.h"
#include "test_utils.h"

namespace {
class SimpleActionsTest : public TempFolderTest {};

std::wstring SystemTool(const wchar_t* name) {
  wchar_t folder[MAX_PATH];
  GetSystemDirectory(folder, MAX_PATH);
  return std::wstring(folder) + L"\\" + name;
}
}  // namespace

TEST_F(SimpleActionsTest, ExecuteRunsProgram) {
  ActionExecute action;
  action.SetInfo(SystemTool(L"cmd.exe").c_str());
  action.SetArguments((L"/c echo done> \"" + Path(L"ran.txt") + L"\"").c_str());

  ASSERT_TRUE(action.StartAction(nullptr));

  // the program runs on its own; give it a moment to write its file
  for (int i = 0; i < 50 && !Exists(L"ran.txt"); ++i) {
    Sleep(100);
  }
  EXPECT_TRUE(Exists(L"ran.txt"));
}

TEST_F(SimpleActionsTest, ExecuteReportsMissingProgram) {
  // used to report success whatever ShellExecute returned
  ActionExecute action;
  action.SetInfo(Path(L"no_such_program.exe").c_str());

  EXPECT_FALSE(action.StartAction(nullptr));
}

TEST_F(SimpleActionsTest, PlaySoundReportsMissingFile) {
  // used to play the default system sound and report success
  ActionPlaySound action;
  action.SetInfo(Path(L"missing.wav").c_str());

  EXPECT_FALSE(action.StartAction(nullptr));
}

TEST(SimpleActions, PauseWaitsConfiguredTime) {
  ActionPause action;
  action.SetPause(200);

  const DWORD started = GetTickCount();
  EXPECT_TRUE(action.StartAction(nullptr));
  EXPECT_GE(GetTickCount() - started, 150u);
}

TEST(SimpleActions, SettingsSurviveSaveAndLoad) {
  ActionPower power;
  power.SetOperation(2);
  power.SetForce(TRUE);
  ActionPause pause;
  pause.SetPause(1234);
  ActionExecute execute;
  execute.SetInfo(L"tool.exe");
  execute.SetArguments(L"--flag \"quoted value\"");

  picojson::object saved_power, saved_pause, saved_execute;
  power.Save(saved_power);
  pause.Save(saved_pause);
  execute.Save(saved_execute);
  ActionPower loaded_power;
  ActionPause loaded_pause;
  ActionExecute loaded_execute;
  ASSERT_TRUE(loaded_power.Load(saved_power));
  ASSERT_TRUE(loaded_pause.Load(saved_pause));
  ASSERT_TRUE(loaded_execute.Load(saved_execute));

  EXPECT_EQ(2u, loaded_power.GetOperation());
  EXPECT_TRUE(loaded_power.IsForce());
  EXPECT_FALSE(loaded_power.IsHibernate());
  EXPECT_EQ(1234u, loaded_pause.GetPause());
  EXPECT_STREQ(L"tool.exe", loaded_execute.GetInfo());
  EXPECT_STREQ(L"--flag \"quoted value\"", loaded_execute.GetArguments());
}

TEST(SimpleActions, ContainerCreatesEveryActionType) {
  ActionsContainer container;
  const TYPE_ENTRY types[] = {TYPE_ACTION_COPY, TYPE_ACTION_SYNC, TYPE_ACTION_EXECUTE, TYPE_ACTION_SHOWMESSAGE, TYPE_ACTION_PLAYSOUND,
                              TYPE_ACTION_PAUSE, TYPE_ACTION_7ZIP, TYPE_ACTION_DELETE, TYPE_ACTION_POWER};
  for (TYPE_ENTRY type : types) {
    LPENTRY entry = container.GetNew(type);
    ASSERT_NE(nullptr, entry) << "type " << int(type);
    EXPECT_EQ(type, entry->GetType());
    EXPECT_NE(0, CString(entry->GetAlias()).GetLength()) << "type " << int(type) << " has no name";
    // copies keep the type, settings and name
    LPENTRY copy = entry->GetNewCopy();
    EXPECT_EQ(type, copy->GetType());
    EXPECT_STREQ(entry->GetAlias(), copy->GetAlias());
    delete copy;
    delete entry;
  }
}
