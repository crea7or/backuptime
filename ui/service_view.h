#pragma once

#include <deque>
#include <memory>

#include "../client/service_client.h"
#include "../schedule.h"

class CBackUpDlg;

namespace backup {
namespace ui {
// UI-thread presentation. List item data stays zero; rows are DTOs, never Entry observers.
class ServiceView {
 public:

  ServiceView(CBackUpDlg& window,
              client::Exchange exchange = client::NativeExchange(),
              std::function<BOOL(Schedule&)> editor = {},
              std::function<bool(const CString&)> question = {});
  ~ServiceView();
  void Initialize();
  void Tick();

  void RefreshNow() {
    refresh_at_ = 0;
    Tick();
  }

  void Selection();
  void New();
  void Edit();
  void Remove();
  void Run();
  void Copy();
  void RunAll();
  void ContextMenu();
  void Stop();
  void FilterChanged();
  void Retry();
  void Resume();
  void Discard();

  bool HasDraft() const {
    return draft_ != nullptr;
  }

  bool Busy() const {
    return session_.State().busy;
  }

  const client::View& Current() const {
    return view_;
  }

 private:

  CString Text(BYTE id) const;
  CString OwnerName(const std::string& sid) const;
  void Render();
  void ClearRows();
  void SaveDraft();
  bool EditDraft();
  const domain::OwnedSchedule* SelectedSchedule() const;
  const picojson::object* SelectedJob() const;
  void UpdateControls();
  CBackUpDlg& window_;
  client::Session session_;
  client::View view_;
  std::function<BOOL(Schedule&)> editor_;
  std::function<bool(const CString&)> question_;
  std::unique_ptr<Schedule> draft_;
  std::optional<domain::OwnedSchedule> origin_;
  std::vector<std::string> filters_;
  std::string filter_;
  CComboBox owners_;
  CButton retry_, resume_, discard_;
  uint64_t serial_ = 0, completion_ = 0, generation_ = 0, refresh_at_ = 0;
  CString notice_;
  CString column_language_;
  bool submitting_draft_ = false, conflict_ = false, stopped_ = false, rendering_ = false;
  std::deque<std::string> run_all_;
  bool run_all_in_flight_ = false;
};
}  // namespace ui
}  // namespace backup
