#include "stdafx.h"
#include "abstract_container.h"

#include <gtest/gtest.h>

#include <limits>
#include <stdexcept>

#include "name_filter.h"

namespace {
class TestContainer : public AbstractContainer {
 public:
  using AbstractContainer::CheckedAppendIndex;
  using AbstractContainer::CheckedEntryCount;

  void SetColumnsWidth(LPELISTCTRL, int) override {}

  LPENTRY GetNew(TYPE_ENTRY type) override { return type == TYPE_FILTER ? new Filter : nullptr; }
};

class TrackedFilter : public Filter {
 public:
  explicit TrackedFilter(int* destroyed) : destroyed_(destroyed) {}
  ~TrackedFilter() override { ++*destroyed_; }

 private:
  int* destroyed_;
};

TEST(AbstractContainer, CountsPreserveTheFullIntRange) {
  const INT_PTR maximum = (std::numeric_limits<int>::max)();
  EXPECT_EQ(0, TestContainer::CheckedEntryCount(0));
  EXPECT_EQ(1, TestContainer::CheckedEntryCount(1));
  EXPECT_EQ(maximum, TestContainer::CheckedEntryCount(maximum));
  EXPECT_THROW(TestContainer::CheckedEntryCount(-1), std::length_error);
  EXPECT_THROW(TestContainer::CheckedEntryCount(maximum + 1), std::length_error);
  EXPECT_THROW(TestContainer::CheckedEntryCount((std::numeric_limits<INT_PTR>::max)()), std::length_error);
}

TEST(AbstractContainer, AppendIndexRejectsUnrepresentableResultingCounts) {
  const INT_PTR maximum = (std::numeric_limits<int>::max)();
  EXPECT_EQ(0, TestContainer::CheckedAppendIndex(0));
  EXPECT_EQ(maximum - 1, TestContainer::CheckedAppendIndex(maximum - 1));
  EXPECT_THROW(TestContainer::CheckedAppendIndex(maximum), std::length_error);
  EXPECT_THROW(TestContainer::CheckedAppendIndex(maximum + 1), std::length_error);
  EXPECT_THROW(TestContainer::CheckedAppendIndex(-1), std::length_error);
}

TEST(AbstractContainer, AppendCountLookupAndRemovalKeepZeroBasedIndices) {
  TestContainer container;
  EXPECT_EQ(0, container.GetEntriesCount());
  EXPECT_EQ(nullptr, container.GetFirstEntry());
  auto* first = new Filter;
  first->SetAlias(L"first");
  auto* second = new Filter;
  second->SetAlias(L"second");
  ASSERT_EQ(0, container.AddEntry(first));
  ASSERT_EQ(1, container.AddEntry(second));
  EXPECT_EQ(2, container.GetEntriesCount());
  EXPECT_EQ(first, container.GetEntry(0));
  EXPECT_EQ(second, container.GetEntry(1));
  EXPECT_EQ(1, container.SearchBy(second));
  EXPECT_EQ(1, container.SearchBy(L"second"));
  ASSERT_TRUE(container.DeleteEntry(first));
  EXPECT_EQ(1, container.GetEntriesCount());
  EXPECT_EQ(second, container.GetEntry(0));
  auto* third = new Filter;
  ASSERT_EQ(1, container.AddEntry(third));
  container.DeleteAll();
  EXPECT_EQ(0, container.GetEntriesCount());
}

TEST(AbstractContainer, SerializationAndIterationKeepEntryOrder) {
  TestContainer container;
  for (const auto* alias : {L"first", L"second", L"third"}) {
    auto* entry = new Filter;
    entry->SetAlias(alias);
    container.AddEntry(entry);
  }
  EXPECT_EQ(container.GetEntry(0), container.GetFirstEntry());
  picojson::object saved;
  ASSERT_TRUE(container.Save(saved, "entries"));
  ASSERT_EQ(3u, saved["entries"].get<picojson::array>().size());
  EXPECT_EQ(container.GetEntry(1), container.GetNextEntry());
  TestContainer restored;
  ASSERT_TRUE(restored.Load(saved, "entries"));
  ASSERT_EQ(3, restored.GetEntriesCount());
  EXPECT_STREQ(L"first", restored.GetEntry(0)->GetAlias());
  EXPECT_STREQ(L"second", restored.GetEntry(1)->GetAlias());
  EXPECT_STREQ(L"third", restored.GetEntry(2)->GetAlias());
}

TEST(AbstractContainer, RemovalAndDestructionReleaseEachOwnedEntryOnce) {
  int destroyed = 0;
  {
    TestContainer container;
    auto* first = new TrackedFilter(&destroyed);
    ASSERT_EQ(0, container.AddEntry(first));
    ASSERT_EQ(1, container.AddEntry(new TrackedFilter(&destroyed)));
    EXPECT_EQ(0, destroyed);
    EXPECT_TRUE(container.DeleteEntry(first));
    EXPECT_EQ(1, destroyed);
    EXPECT_EQ(1, container.GetEntriesCount());
  }
  EXPECT_EQ(2, destroyed);
}
}  // namespace
