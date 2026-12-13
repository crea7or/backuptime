#include "stdafx.h"

#include <crtdbg.h>

#include <vector>

#include "action_copy.h"
#include "action_pause.h"
#include "action_show_message.h"
#include "schedule_runner.h"
#include "schedules_container.h"
#include "test_utils.h"

namespace {
// Fires for a device event naming drive T:, so tests can trigger schedules on demand.
class TestEvent : public Event {
 public:

  TestEvent() : Event(TYPE_EVENT_DEVICE) {
  }

  LPENTRY GetNewCopy() override {
    TestEvent* copy = new TestEvent;
    *copy = *this;
    return copy;
  }

  int GetImage() override {
    return 0;
  }

  BOOL Edit(DWORD) override {
    return FALSE;
  }

  BOOL Check(const EVENT_DATA& data, EVENT_RESULT& result) override {
    if (data.messageData != L"T:\\") {
      return FALSE;
    }
    FillResult(result);
    return TRUE;
  }
};

EVENT_DATA DeviceEvent(const wchar_t* drive) {
  EVENT_DATA data;
  data.type = TYPE_EVENT_DEVICE;
  data.messageData = drive;
  return data;
}

class RecordingHost : public ScheduleRunnerHost {
 public:

  explicit RecordingHost(SchedulesContainer* schedules) : schedules_(schedules) {
  }

  void OnScheduleRemoving(Schedule* schedule) override {
    // still in the container when the host hears about it
    removed_while_listed.push_back(schedules_->SearchBy(schedule) != -1);
  }

  void ShowUserMessage(LPCWSTR text) override {
    messages.push_back(text);
    message_threads.push_back(GetCurrentThreadId());
  }

  void OnJobsChanged() override {
    ++job_changes;
  }

  std::atomic<int> job_changes{0};
  std::vector<bool> removed_while_listed;
  std::vector<CString> messages;
  std::vector<DWORD> message_threads;

 private:

  SchedulesContainer* schedules_;
};

class ScheduleRunnerTest : public TempFolderTest {
 protected:

  ScheduleRunnerTest() : runner_(&schedules_), host_(&schedules_) {
  }

  void SetUp() override {
    TempFolderTest::SetUp();
    MakeFolder(L"src");
    WriteText(L"src/a.txt", "alpha");
  }

  void TearDown() override {
    // never leave a job behind that still uses the test folder
    EXPECT_TRUE(runner_.WaitForJobs(10000));
    runner_.CollectFinishedJobs();
    TempFolderTest::TearDown();
  }

  ActionCopy* AddCopy(Schedule* schedule, const std::wstring& target) {
    ActionCopy* copy = new ActionCopy;
    FilesFolder* from = new FilesFolder;
    from->SetAlias(Path(L"src").c_str());
    from->SetContent(TRUE);
    FilesFolder* to = new FilesFolder;
    to->SetAlias(Path(target).c_str());
    copy->GetSourceFolders()->AddEntry(from);
    copy->GetDestinationFolders()->AddEntry(to);
    schedule->GetActions()->AddEntry(copy);
    return copy;
  }

  ActionPause* AddPause(Schedule* schedule, DWORD milliseconds) {
    ActionPause* pause = new ActionPause;
    pause->SetPause(milliseconds);
    schedule->GetActions()->AddEntry(pause);
    return pause;
  }

  Schedule* AddSchedule(BOOL with_event = TRUE) {
    Schedule* schedule = new Schedule;
    schedule->SetAlias(L"test schedule");
    if (with_event) {
      schedule->GetEvents()->AddEntry(new TestEvent);
    }
    schedules_.AddEntry(schedule);
    return schedule;
  }

  void Finish() {
    ASSERT_TRUE(runner_.WaitForJobs(10000));
  }

  SchedulesContainer schedules_;
  ScheduleRunner runner_;
  RecordingHost host_;
};

bool IsZero(const FILETIME* time) {
  return time->dwHighDateTime == 0 && time->dwLowDateTime == 0;
}
}  // namespace

TEST_F(ScheduleRunnerTest, MatchingEventStartsActiveSchedules) {
  AddCopy(AddSchedule(), L"dst");
  Schedule* inactive = AddSchedule();
  inactive->SetActive(FALSE);
  AddCopy(inactive, L"inactive_dst");

  EXPECT_EQ(0, runner_.HandleEvent(DeviceEvent(L"X:\\")));
  EXPECT_EQ(1, runner_.HandleEvent(DeviceEvent(L"T:\\")));
  Finish();

  EXPECT_EQ("alpha", ReadText(L"dst/a.txt"));
  EXPECT_FALSE(Exists(L"inactive_dst"));
}

TEST_F(ScheduleRunnerTest, RunNowIgnoresInactiveSchedule) {
  Schedule* schedule = AddSchedule(FALSE);
  AddCopy(schedule, L"dst");
  schedule->SetActive(FALSE);

  EXPECT_FALSE(runner_.RunNow(schedule));
  EXPECT_EQ(0, runner_.GetRunningJobsCount());

  schedule->SetActive(TRUE);
  EXPECT_TRUE(runner_.RunNow(schedule));
  Finish();
  EXPECT_EQ("alpha", ReadText(L"dst/a.txt"));
}

TEST_F(ScheduleRunnerTest, ProgressReachesScheduleOnlyWhenCollected) {
  Schedule* schedule = AddSchedule(FALSE);
  ActionCopy* copy = AddCopy(schedule, L"dst");

  ASSERT_TRUE(runner_.RunNow(schedule));
  Finish();
  // the job must not write into the schedule from its own thread
  EXPECT_TRUE(IsZero(copy->GetTimeOfLastBackUpPtr()));

  EXPECT_TRUE(runner_.CollectFinishedJobs());
  EXPECT_FALSE(IsZero(copy->GetTimeOfLastBackUpPtr()));
}

TEST_F(ScheduleRunnerTest, CountsRunningJobs) {
  Schedule* schedule = AddSchedule(FALSE);
  AddPause(schedule, 300);

  ASSERT_TRUE(runner_.RunNow(schedule));
  EXPECT_EQ(1, runner_.GetRunningJobsCount());
  Finish();
  EXPECT_EQ(0, runner_.GetRunningJobsCount());
}

TEST_F(ScheduleRunnerTest, NotifiesHostOfJobLifecycle) {
  Schedule* schedule = AddSchedule(FALSE);
  AddPause(schedule, 50)->SetAlias(L"Notify on action change");
  runner_.SetHost(&host_);
  ASSERT_TRUE(runner_.RunNow(schedule));
  EXPECT_GE(host_.job_changes.load(), 1);
  Finish();
  runner_.CollectFinishedJobs();
  EXPECT_EQ(4, host_.job_changes.load()); // start, action begins, action clears, exit
  runner_.SetHost(nullptr);
}

TEST_F(ScheduleRunnerTest, ActiveJobsReportActionsAndStopIndividualRuns) {
  Schedule* schedule = AddSchedule();
  ActionPause* pause = AddPause(schedule, 30000);
  pause->SetAlias(L"Wait for stop");
  AddCopy(schedule, L"must_not_run");
  ASSERT_TRUE(runner_.RunNow(schedule));
  ASSERT_TRUE(runner_.RunNow(schedule));

  auto jobs = runner_.GetActiveJobs();
  ASSERT_EQ(2u, jobs.size());
  const UINT_PTR first = jobs[0].id;
  const UINT_PTR second = jobs[1].id;
  EXPECT_NE(first, second);
  const ULONGLONG deadline = GetTickCount64() + 2000;
  while (jobs.size() == 2 && jobs[0].actionName.IsEmpty() && GetTickCount64() < deadline) {
    Sleep(10);
    jobs = runner_.GetActiveJobs();
  }
  if (jobs.size() == 2) {
    EXPECT_STREQ(schedule->GetAlias(), jobs[0].scheduleName.GetString());
    EXPECT_STREQ(pause->GetAlias(), jobs[0].actionName.GetString());
  } else {
    ADD_FAILURE() << "Both jobs should still be running";
  }
  runner_.StopJob(first);
  jobs = runner_.GetActiveJobs();
  EXPECT_FALSE(jobs.empty());
  if (!jobs.empty()) {
    EXPECT_EQ(second, jobs.back().id);
    EXPECT_FALSE(jobs.back().stopping);
  }
  runner_.StopJob(second);
  EXPECT_TRUE(runner_.WaitForJobs(2000));
  EXPECT_TRUE(runner_.GetActiveJobs().empty());
  EXPECT_FALSE(Exists(L"must_not_run"));
}

TEST_F(ScheduleRunnerTest, StopAndJoinCancelsEveryWorkerAndCollectsProgress) {
  Schedule* schedule = AddSchedule(FALSE);
  ActionCopy* copy = AddCopy(schedule, L"completed");
  auto* pause = AddPause(schedule, 30000);
  pause->SetAlias(L"Wait after copy");
  AddCopy(schedule, L"must_not_run");
  ASSERT_TRUE(runner_.RunNow(schedule));

  const ULONGLONG deadline = GetTickCount64() + 3000;
  auto jobs = runner_.GetActiveJobs();
  while (!jobs.empty() && jobs.front().actionName != L"Wait after copy" && GetTickCount64() < deadline) {
    Sleep(10);
    jobs = runner_.GetActiveJobs();
  }
  EXPECT_TRUE(!jobs.empty() && jobs.front().actionName == L"Wait after copy");
  ASSERT_TRUE(runner_.RunNow(schedule));

  EXPECT_TRUE(runner_.StopAndJoinJobs());
  EXPECT_TRUE(runner_.GetActiveJobs().empty());
  EXPECT_FALSE(runner_.CollectFinishedJobs());
  EXPECT_FALSE(IsZero(copy->GetTimeOfLastBackUpPtr()));
  EXPECT_FALSE(Exists(L"must_not_run"));
}

TEST_F(ScheduleRunnerTest, ScheduleDeletedWhileJobRuns) {
  // Used to write the last backup time into the freed schedule when the job ended.
  Schedule* schedule = AddSchedule(FALSE);
  AddPause(schedule, 300);
  AddCopy(schedule, L"dst");

  ASSERT_TRUE(runner_.RunNow(schedule));
  ASSERT_TRUE(schedules_.DeleteEntry(schedule));
  Finish();

  EXPECT_FALSE(runner_.CollectFinishedJobs());
  EXPECT_TRUE(_CrtCheckMemory());
  EXPECT_EQ("alpha", ReadText(L"dst/a.txt"));  // the job itself still completed
}

TEST_F(ScheduleRunnerTest, ActionDeletedWhileJobRuns) {
  Schedule* schedule = AddSchedule(FALSE);
  AddPause(schedule, 300);
  ActionCopy* copy = AddCopy(schedule, L"dst");
  ActionCopy* kept = AddCopy(schedule, L"dst2");

  ASSERT_TRUE(runner_.RunNow(schedule));
  ASSERT_TRUE(schedule->GetActions()->DeleteEntry(copy));
  Finish();
  runner_.CollectFinishedJobs();

  EXPECT_TRUE(_CrtCheckMemory());
  EXPECT_FALSE(IsZero(kept->GetTimeOfLastBackUpPtr()));  // the remaining action still gets its progress
}

TEST_F(ScheduleRunnerTest, DeleteAfterEventRemovesSchedule) {
  // Used to send a window message nobody handled, so such schedules were never deleted.
  runner_.SetHost(&host_);
  Schedule* schedule = AddSchedule();
  schedule->SetDeleteAfterEvent(TRUE);
  AddCopy(schedule, L"dst");
  AddCopy(AddSchedule(), L"dst_other");

  EXPECT_EQ(2, runner_.HandleEvent(DeviceEvent(L"T:\\")));
  Finish();

  ASSERT_EQ(1u, host_.removed_while_listed.size());
  EXPECT_TRUE(host_.removed_while_listed[0]);
  EXPECT_EQ(1, schedules_.GetEntriesCount());
  EXPECT_EQ("alpha", ReadText(L"dst/a.txt"));  // it still ran once
  EXPECT_EQ("alpha", ReadText(L"dst_other/a.txt"));
  runner_.SetHost(nullptr);
}

TEST_F(ScheduleRunnerTest, ShowMessageGoesToHostOnJobThread) {
  runner_.SetHost(&host_);
  Schedule* schedule = AddSchedule(FALSE);
  ActionShowMessage* message = new ActionShowMessage;
  message->SetInfo(L"backup finished");
  schedule->GetActions()->AddEntry(message);

  ASSERT_TRUE(runner_.RunNow(schedule));
  Finish();

  ASSERT_EQ(1u, host_.messages.size());
  EXPECT_STREQ(L"backup finished", host_.messages[0]);
  EXPECT_NE(GetCurrentThreadId(), host_.message_threads[0]);
  runner_.SetHost(nullptr);
}

TEST_F(ScheduleRunnerTest, ShowMessageWithoutHostIsLogged) {
  Schedule* schedule = AddSchedule(FALSE);
  ActionShowMessage* message = new ActionShowMessage;
  message->SetInfo(L"nobody is watching");
  schedule->GetActions()->AddEntry(message);

  ASSERT_TRUE(runner_.RunNow(schedule));
  Finish();

  bool logged = false;
  for (int index = 0; index < Core()->GetMessages()->GetEntriesCount(); ++index) {
    logged = logged || CString(Core()->GetMessages()->GetEntry(index)->GetDescription()) == L"nobody is watching";
  }
  EXPECT_TRUE(logged);
}

TEST(EntryRuntimeId, CopiesGetTheirOwnId) {
  ActionPause original;
  ActionPause* copy = static_cast<ActionPause*>(original.GetNewCopy());
  EXPECT_NE(0u, original.GetRuntimeId());
  EXPECT_NE(original.GetRuntimeId(), copy->GetRuntimeId());

  ActionPause assigned;
  const uint64_t id = assigned.GetRuntimeId();
  assigned = original;
  EXPECT_EQ(id, assigned.GetRuntimeId());
  delete copy;
}
