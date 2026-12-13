#include "stdafx.h"

#include <atomic>
#include <thread>

#include "action_7zip.h"
#include "action_copy.h"
#include "action_delete.h"
#include "action_execute.h"
#include "action_pause.h"
#include "action_power.h"
#include "action_sync.h"
#include "event_device.h"
#include "event_time.h"
#include "folder_custom.h"
#include "folder_dynamic.h"
#include "name_filter.h"
#include "schedules_container.h"
#include "test_utils.h"

namespace {
const uint64_t kLastBackup = 133000000001234567ULL;  // a FILETIME with both halves set

FILETIME AsFileTime(uint64_t value) {
  FILETIME time;
  time.dwLowDateTime = DWORD(value);
  time.dwHighDateTime = DWORD(value >> 32);
  return time;
}

uint64_t AsNumber(const FILETIME* time) {
  return (uint64_t(time->dwHighDateTime) << 32) | time->dwLowDateTime;
}

// A real UTC minute with the matching day of week, as the application stores it
CompactTime Minute(WORD year, WORD month, WORD day, WORD hour, WORD minute) {
  SYSTEMTIME st = {year, month, 0, day, hour, minute, 0, 0};
  FILETIME ft;
  SystemTimeToFileTime(&st, &ft);
  FileTimeToSystemTime(&ft, &st);  // fills in the day of week
  return CompactTime(st);
}

FilesFolder* SourceFolder() {
  FilesFolder* folder = new FilesFolder;
  folder->SetAlias(L"C:\\\x0414\x0430\x043D\x043D\x044B\x0435\\src");  // non-ASCII path
  folder->SetDescription(L"source folder");
  folder->SetContent(TRUE);
  folder->SetSubFolders(TRUE);
  Filter* filter = new Filter;
  filter->SetAlias(L"*.tmp");
  folder->GetFilters()->AddEntry(filter);
  folder->GetFilters()->SetMode(1);
  folder->GetFilters()->GetFlags()->SetFlag(enFILTERS_HIDDEN, TRUE);
  folder->GetFilters()->SetRespectGitIgnore(true);
  return folder;
}

// Builds a schedule using every action and event type with non-default values.
Schedule* FullSchedule() {
  Schedule* schedule = new Schedule;
  schedule->SetAlias(L"Nightly \x00FC");
  schedule->SetDescription(L"described schedule");
  schedule->SetActive(FALSE);
  schedule->SetDeleteAfterEvent(TRUE);

  ActionCopy* copy = new ActionCopy;
  copy->SetDescription(L"copy description");
  copy->GetSourceFolders()->AddEntry(SourceFolder());
  FolderCustom* registry = new FolderCustom;
  registry->SetCustomType(CUSTOM_FOLDER_TYPE::REGISTRY);
  registry->SetHkey(2);
  registry->SetConfiguration(L"Software\\Vendor\\Path");
  copy->GetDestinationFolders()->AddEntry(registry);
  copy->SetOptionOnlyNewAndModified(TRUE);
  copy->SetOptionCopyFullSourceEveryValue(7);
  copy->SetOptionCopyFullSourceEveryType(1);
  copy->SetBackupsSinceFullSource(3);
  FILETIME last = AsFileTime(kLastBackup);
  copy->SetTimeOfLastBackup(&last);
  schedule->GetActions()->AddEntry(copy);

  ActionSync* sync = new ActionSync;
  sync->GetSourceFolders()->AddEntry(SourceFolder());
  FolderDynamic* dynamic = new FolderDynamic;
  dynamic->SetDescription(L"D:\\backups");
  dynamic->SetConfiguration(L"%Y-%m-%d");
  sync->GetDestinationFolders()->AddEntry(dynamic);
  sync->SetDeleteExtra(FALSE);
  sync->SetReplaceReadOnly(TRUE);
  schedule->GetActions()->AddEntry(sync);

  Action7zip* archive = new Action7zip;
  archive->SetInfo(L"archive %Y");
  schedule->GetActions()->AddEntry(archive);

  ActionExecute* execute = new ActionExecute;
  execute->SetInfo(L"C:\\tools\\after.cmd");
  execute->SetArguments(L"--quiet \"x y\"");
  schedule->GetActions()->AddEntry(execute);

  ActionPause* pause = new ActionPause;
  pause->SetPause(4321);
  schedule->GetActions()->AddEntry(pause);

  ActionPower* power = new ActionPower;
  power->SetOperation(1);
  power->SetForce(TRUE);
  schedule->GetActions()->AddEntry(power);

  ActionDelete* remove = new ActionDelete;
  remove->SetOptionDeleteFolders(FALSE);
  remove->SetOptionDeleteReadOnly(FALSE);
  schedule->GetActions()->AddEntry(remove);

  EventTime* time = new EventTime;
  time->SetActivationTime(Minute(2026, 10, 29, 23, 45));
  time->SetWeekDays(WEEK_DAYS(uint8_t(WEEK_DAYS::MONDAY) | uint8_t(WEEK_DAYS::FRIDAY)));
  time->SetSelectedPeriodicity(PERIODICITY::HOURS);
  time->SetPeriodicityValue(6);
  time->SetLastActivationTime(Minute(2026, 11, 2, 5, 0));
  schedule->GetEvents()->AddEntry(time);

  EventDevice* device = new EventDevice;
  device->SetDeviceName(L"BACKUP*");
  device->SetStates(DEVICE_STATE::DISCONNECTED);
  schedule->GetEvents()->AddEntry(device);
  return schedule;
}

// Saves through the real JSON text, as the application does, and loads it back.
void RoundTrip(SchedulesContainer* from, SchedulesContainer* to) {
  picojson::value saved;
  saved.set<picojson::object>(picojson::object());
  ASSERT_TRUE(from->Save(saved.get<picojson::object>(), "schedules"));
  picojson::value parsed;
  ASSERT_EQ("", picojson::parse(parsed, saved.serialize()));
  ASSERT_TRUE(to->Load(parsed.get<picojson::object>(), "schedules"));
}

template <class T>
T* ActionAt(Schedule* schedule, int index) {
  T* action = dynamic_cast<T*>(schedule->GetActions()->GetEntry(index));
  EXPECT_NE(nullptr, action) << "action " << index;
  return action;
}

void ExpectSourceFolder(FoldersContainer* folders) {
  ASSERT_EQ(1, folders->GetEntriesCount());
  FilesFolder* folder = dynamic_cast<FilesFolder*>(folders->GetEntry(0));
  ASSERT_NE(nullptr, folder);
  EXPECT_STREQ(L"C:\\\x0414\x0430\x043D\x043D\x044B\x0435\\src", folder->GetAlias());
  EXPECT_STREQ(L"source folder", folder->GetDescription());
  EXPECT_TRUE(folder->GetContent());
  EXPECT_TRUE(folder->GetSubFolders());
  ASSERT_EQ(1, folder->GetFilters()->GetEntriesCount());
  EXPECT_STREQ(L"*.tmp", folder->GetFilters()->GetEntry(0)->GetAlias());
  EXPECT_EQ(1, folder->GetFilters()->GetMode());
  EXPECT_TRUE(folder->GetFilters()->GetFlags()->GetFlag(enFILTERS_HIDDEN));
  EXPECT_TRUE(folder->GetFilters()->GetRespectGitIgnore());
}
}  // namespace

TEST(Persistence, ScheduleRestoresEveryValue) {
  SchedulesContainer original, restored;
  original.AddEntry(FullSchedule());
  RoundTrip(&original, &restored);

  ASSERT_EQ(1, restored.GetEntriesCount());
  Schedule* schedule = dynamic_cast<Schedule*>(restored.GetEntry(0));
  EXPECT_STREQ(L"Nightly \x00FC", schedule->GetAlias());
  EXPECT_STREQ(L"described schedule", schedule->GetDescription());  // was never saved
  EXPECT_FALSE(schedule->IsActive());
  EXPECT_TRUE(schedule->IsDeleteAfterEvent());
  ASSERT_EQ(7, schedule->GetActions()->GetEntriesCount());
  ASSERT_EQ(2, schedule->GetEvents()->GetEntriesCount());

  ActionCopy* copy = ActionAt<ActionCopy>(schedule, 0);
  EXPECT_STREQ(L"copy description", copy->GetDescription());
  ExpectSourceFolder(copy->GetSourceFolders());
  FolderCustom* registry = dynamic_cast<FolderCustom*>(copy->GetDestinationFolders()->GetEntry(0));
  ASSERT_NE(nullptr, registry);
  EXPECT_EQ(CUSTOM_FOLDER_TYPE::REGISTRY, registry->GetCustomType());
  EXPECT_EQ(2, registry->GetHkey());  // was read from the wrong key
  EXPECT_STREQ(L"Software\\Vendor\\Path", registry->GetConfiguration());
  EXPECT_TRUE(copy->GetOptionOnlyNewAndModified());
  EXPECT_EQ(7u, copy->GetOptionCopyFullSourceEveryValue());
  EXPECT_EQ(1u, copy->GetOptionCopyFullSourceEveryType());
  EXPECT_EQ(3u, copy->GetBackupsSinceFullSource());
  EXPECT_EQ(kLastBackup, AsNumber(copy->GetTimeOfLastBackUpPtr()));  // was saved as 0 or 1

  ActionSync* sync = ActionAt<ActionSync>(schedule, 1);
  ExpectSourceFolder(sync->GetSourceFolders());
  FolderDynamic* dynamic = dynamic_cast<FolderDynamic*>(sync->GetDestinationFolders()->GetEntry(0));
  ASSERT_NE(nullptr, dynamic);
  EXPECT_STREQ(L"%Y-%m-%d", dynamic->GetConfiguration());
  EXPECT_FALSE(sync->GetDeleteExtra());
  EXPECT_TRUE(sync->GetReplaceReadOnly());

  EXPECT_STREQ(L"archive %Y", ActionAt<Action7zip>(schedule, 2)->GetInfo());
  ActionExecute* execute = ActionAt<ActionExecute>(schedule, 3);
  EXPECT_STREQ(L"C:\\tools\\after.cmd", execute->GetInfo());
  EXPECT_STREQ(L"--quiet \"x y\"", execute->GetArguments());
  EXPECT_EQ(4321u, ActionAt<ActionPause>(schedule, 4)->GetPause());
  ActionPower* power = ActionAt<ActionPower>(schedule, 5);
  EXPECT_EQ(1u, power->GetOperation());
  EXPECT_TRUE(power->IsForce());
  ActionDelete* remove = ActionAt<ActionDelete>(schedule, 6);
  EXPECT_FALSE(remove->GetOptionDeleteFolders());
  EXPECT_FALSE(remove->GetOptionDeleteReadOnly());

  EventTime* time = dynamic_cast<EventTime*>(schedule->GetEvents()->GetEntry(0));
  ASSERT_NE(nullptr, time);
  EXPECT_TRUE(time->GetActivationTime() == Minute(2026, 10, 29, 23, 45));
  EXPECT_EQ(uint8_t(WEEK_DAYS::MONDAY) | uint8_t(WEEK_DAYS::FRIDAY), uint8_t(time->GetWeekDays()));
  EXPECT_EQ(PERIODICITY::HOURS, time->GetPeriodicity());
  EXPECT_EQ(6u, time->GetPeriodicityValue());
  EXPECT_TRUE(time->GetLastActivationTime() == Minute(2026, 11, 2, 5, 0));
  EventDevice* device = dynamic_cast<EventDevice*>(schedule->GetEvents()->GetEntry(1));
  ASSERT_NE(nullptr, device);
  EXPECT_STREQ(L"BACKUP*", device->GetDeviceName());
  EXPECT_EQ(DEVICE_STATE::DISCONNECTED, device->GetStates());
}

TEST(Persistence, NeverActivatedStaysNeverActivated) {
  // An unset time used to come back as 1 January 1970.
  SchedulesContainer original, restored;
  Schedule* schedule = new Schedule;
  EventTime* time = new EventTime;  // starts without a last activation
  ASSERT_TRUE(time->GetLastActivationTime().IsEmpty());
  schedule->GetEvents()->AddEntry(time);
  original.AddEntry(schedule);

  RoundTrip(&original, &restored);

  Event* event = dynamic_cast<Event*>(dynamic_cast<Schedule*>(restored.GetEntry(0))->GetEvents()->GetEntry(0));
  EXPECT_TRUE(event->GetLastActivationTime().IsEmpty());
}

TEST(Persistence, SecondRoundTripIsIdentical) {
  // what is loaded and saved again must not drift
  SchedulesContainer original, first, second;
  original.AddEntry(FullSchedule());
  RoundTrip(&original, &first);
  RoundTrip(&first, &second);
  picojson::object a, b;
  first.Save(a, "schedules");
  second.Save(b, "schedules");
  EXPECT_EQ(picojson::value(a).serialize(), picojson::value(b).serialize());
}

TEST(Persistence, UnknownEntriesDoNotHideTheRest) {
  SchedulesContainer original, restored;
  original.AddEntry(FullSchedule());
  original.AddEntry(FullSchedule());
  picojson::object saved;
  original.Save(saved, "schedules");
  picojson::array& schedules = saved["schedules"].get<picojson::array>();
  picojson::object unknown;
  unknown["type"] = picojson::value(int64_t(999));
  schedules.insert(schedules.begin() + 1, picojson::value(unknown));

  restored.Load(saved, "schedules");

  EXPECT_EQ(2, restored.GetEntriesCount());
}

namespace {
class PersistenceFileTest : public TempFolderTest {
 protected:

  void SetUp() override {
    TempFolderTest::SetUp();
    previous_ = Core()->GetRunTimeSet()->m_csUserDataFolder;
    Core()->GetRunTimeSet()->m_csUserDataFolder = root_.c_str();
  }

  void TearDown() override {
    Core()->GetRunTimeSet()->m_csUserDataFolder = previous_;
    TempFolderTest::TearDown();
  }

  CString previous_;
};
}  // namespace

TEST_F(PersistenceFileTest, FileRoundTripLeavesNoTemporaryFile) {
  SchedulesContainer original, restored;
  original.AddEntry(FullSchedule());

  ASSERT_TRUE(Core()->SerializeContainer(L"schedules", &original, TRUE));
  EXPECT_TRUE(Exists(L"schedules.json"));
  EXPECT_FALSE(Exists(L"schedules.json.tmp"));
  ASSERT_TRUE(Core()->SerializeContainer(L"schedules", &restored, FALSE));

  ASSERT_EQ(1, restored.GetEntriesCount());
  EXPECT_STREQ(L"described schedule", restored.GetEntry(0)->GetDescription());
}

TEST_F(PersistenceFileTest, UnreadableFileIsKeptNotOverwritten) {
  // A damaged file used to load as empty and be replaced by the next save.
  WriteText(L"schedules.json", "{\"schedules\": [ truncated");
  SchedulesContainer loaded;

  EXPECT_FALSE(Core()->SerializeContainer(L"schedules", &loaded, FALSE));
  EXPECT_EQ(0, loaded.GetEntriesCount());
  EXPECT_EQ("{\"schedules\": [ truncated", ReadText(L"schedules.json.unreadable"));
  EXPECT_NE(-1, LastMessage().Find(L"unreadable"));

  ASSERT_TRUE(Core()->SerializeContainer(L"schedules", &loaded, TRUE));
  EXPECT_EQ("{\"schedules\": [ truncated", ReadText(L"schedules.json.unreadable"));
}

TEST(Persistence, MessagesSaveWhileJobsLog) {
  // the log is saved on the UI thread while job threads keep adding messages
  // A bounded writer: an endless tight loop starves the saving thread (critical
  // sections are not fair) and grows the log without limit.
  MessagesContainer messages;
  std::atomic<bool> done(false);
  std::thread writer([&] {
    for (int i = 0; i < 2000; ++i) {
      messages.AddMessage(L"from a job", MICON_INFO);
      if (i % 50 == 0) {
        Sleep(0);
      }
    }
    done = true;
  });
  int saves = 0;
  while (!done || saves == 0) {
    picojson::object saved;
    messages.Save(saved, "schedules");
    ++saves;
  }
  writer.join();
  EXPECT_TRUE(_CrtCheckMemory());
  EXPECT_EQ(2000, messages.GetEntriesCount());
}
