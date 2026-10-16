// Document modified at : Sunday, January 24, 2010 4:03:06 AM , by user : Pavel Sokolov , from computer : CREA7OR
// EventTimeDialog.cpp : implementation file
#include "stdafx.h"

#include "event_time_dialog.h"

#include "resource.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif


DWORD g_controls006[] = {LNG_TIME_EVENT_ACTIVATE_EVENT_ON_TIME,
                         IDC_06_STATIC_00,
                         LNG_COMMON_OK,
                         IDOK,
                         LNG_COMMON_CANCEL,
                         IDCANCEL,
                         LNG_COMMON_ALIAS,
                         IDC_06_STATIC_03,
                         LNG_COMMON_DESCRIPTION,
                         IDC_06_STATIC_04,
                         LNG_TIME_EVENT_DATE,
                         IDC_06_STATIC_01,
                         LNG_TIME_EVENT_TIME,
                         IDC_06_STATIC_02,
                         LNG_TIME_EVENT_ENABLE_PERIODICITY,
                         IDC_06_CHECK_PERIODICITY,
                         LNG_TIME_EVENT_EVERY_YEAR,
                         IDC_06_RADIO_YEAR,
                         LNG_TIME_EVENT_EVERY_MONTH,
                         IDC_06_RADIO_MONTH,
                         LNG_TIME_EVENT_EVERY_DAY,
                         IDC_06_RADIO_DAY,
                         LNG_TIME_EVENT_EVERY_HOUR,
                         IDC_06_RADIO_HOUR,
                         LNG_TIME_EVENT_EVERY_MINUTE,
                         IDC_06_RADIO_MINUTE,
                         LNG_TIME_EVENT_ENABLE_DAYS_OF_WEEK_FILTER,
                         IDC_06_CHECK_DAYOFWEEK,
                         LNG_TIME_EVENT_SUNDAY,
                         IDC_06_CHECK_WEEK_SUNDAY,
                         LNG_TIME_EVENT_MONDAY,
                         IDC_06_CHECK_WEEK_MONDAY,
                         LNG_TIME_EVENT_TUESDAY,
                         IDC_06_CHECK_WEEK_TUESDAY,
                         LNG_TIME_EVENT_WEDNESDAY,
                         IDC_06_CHECK_WEEK_WEDNESDAY,
                         LNG_TIME_EVENT_THURSDAY,
                         IDC_06_CHECK_WEEK_THURSDAY,
                         LNG_TIME_EVENT_FRIDAY,
                         IDC_06_CHECK_WEEK_FRIDAY,
                         LNG_TIME_EVENT_SATURDAY,
                         IDC_06_CHECK_WEEK_SATURDAY,
                         0};

DWORD g_tool_tips006[] = {LNG_TOOLTIP_COMMON_HELP_BUTTON, IDC_06_BUTTON_HELP, 0};

EventTimeDialog::EventTimeDialog(EventTimePointer event, CWnd* parent_window) : CEDialog(EventTimeDialog::IDD, parent_window) {
  tool_tips_ = g_tool_tips006;
  event_ = event;
  //{{AFX_DATA_INIT( EventTimeDialog )
  time_ctrl_ = 0;
  date_ctrl_ = 0;
  //}}AFX_DATA_INIT
  alias_ = event_->GetAlias();
  description_ = event_->GetDescription();
  old_alias_ = alias_;

  time_ctrl_ = event_->GetActivationTime().GetInMinutes() * 60;
  date_ctrl_ = event_->GetActivationTime().GetInMinutes() * 60;

  friday_ = event_->GetWeekDaysFilter(WeekDays::FRIDAY);
  monday_ = event_->GetWeekDaysFilter(WeekDays::MONDAY);
  sunday_ = event_->GetWeekDaysFilter(WeekDays::SUNDAY);
  saturday_ = event_->GetWeekDaysFilter(WeekDays::SATURDAY);
  thursday_ = event_->GetWeekDaysFilter(WeekDays::THURSDAY);
  tuesday_ = event_->GetWeekDaysFilter(WeekDays::TUESDAY);
  wednesday_ = event_->GetWeekDaysFilter(WeekDays::WEDNESDAY);

  days_count_ = event_->GetPeriodicityValue();
  hours_count_ = event_->GetPeriodicityValue();
  minutes_count_ = event_->GetPeriodicityValue();
}

void EventTimeDialog::DoDataExchange(CDataExchange* data_exchange) {
  CEDialog::DoDataExchange(data_exchange);
  //{{AFX_DATA_MAP( EventTimeDialog )
  DDX_Control(data_exchange, IDC_06_BUTTON_HELP, button_help06_);
  DDX_Control(data_exchange, IDC_06_TIMEPICKER, date_time_ctrl_);
  DDX_Control(data_exchange, IDC_06_CHECK_PERIODICITY, periodicity_);
  DDX_Control(data_exchange, IDC_06_CHECK_DAYOFWEEK, days_of_week_);
  DDX_Text(data_exchange, IDC_EDIT_ALIAS, alias_);
  DDX_Text(data_exchange, IDC_EDIT_DESCRIPTION, description_);
  DDX_Check(data_exchange, IDC_06_CHECK_WEEK_FRIDAY, friday_);
  DDX_Check(data_exchange, IDC_06_CHECK_WEEK_MONDAY, monday_);
  DDX_Check(data_exchange, IDC_06_CHECK_WEEK_SUNDAY, sunday_);
  DDX_Check(data_exchange, IDC_06_CHECK_WEEK_SATURDAY, saturday_);
  DDX_Check(data_exchange, IDC_06_CHECK_WEEK_THURSDAY, thursday_);
  DDX_Check(data_exchange, IDC_06_CHECK_WEEK_TUESDAY, tuesday_);
  DDX_Check(data_exchange, IDC_06_CHECK_WEEK_WEDNESDAY, wednesday_);
  DDX_DateTimeCtrl(data_exchange, IDC_06_TIMEPICKER, time_ctrl_);
  DDX_DateTimeCtrl(data_exchange, IDC_06_DATEPICKER, date_ctrl_);
  DDX_Text(data_exchange, IDC_06_EDIT_DAYS_COUNT, days_count_);
  DDV_MinMaxInt(data_exchange, days_count_, 1, 65000);
  DDX_Text(data_exchange, IDC_06_EDIT_HOURS_COUNT, hours_count_);
  DDV_MinMaxInt(data_exchange, hours_count_, 1, 65000);
  DDX_Text(data_exchange, IDC_06_EDIT_MINUTES_COUNT, minutes_count_);
  DDV_MinMaxInt(data_exchange, minutes_count_, 1, 65000);
  //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP(EventTimeDialog, CEDialog)
//{{AFX_MSG_MAP( EventTimeDialog )
ON_BN_CLICKED(IDC_06_BUTTON_HELP, &EventTimeDialog::OnButtonHelp)
//}}AFX_MSG_MAP
END_MESSAGE_MAP()

BOOL EventTimeDialog::OnInitDialog() {
  CEDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow(this, g_controls006);

  periodicity_.Init();
  days_of_week_.Init();
  periodicity_.SetCheck(event_->GetPeriodicity() != Periodicity::NO_PERIODICITY);
  days_of_week_.SetCheck(event_->GetWeekDays() != WeekDays::NO_WEEK_FILTER);

  int check_button = IDC_06_RADIO_DAY;
  switch (event_->GetPeriodicity()) {
    case Periodicity::MONTHS:
      check_button = IDC_06_RADIO_MONTH;
      break;
    case Periodicity::DAYS:
      check_button = IDC_06_RADIO_DAY;
      break;
    case Periodicity::HOURS:
      check_button = IDC_06_RADIO_HOUR;
      break;
    case Periodicity::MINUTES:
      check_button = IDC_06_RADIO_MINUTE;
      break;
    case Periodicity::YEARS:
      check_button = IDC_06_RADIO_YEAR;
      break;
  };
  if (check_button != 0) {
    CheckRadioButton(IDC_06_RADIO_DAY, IDC_06_RADIO_YEAR, check_button);
  }

  button_help06_.SetIcon(IDI_ICON_HELP_SMALL);

  return TRUE;
}

void EventTimeDialog::OnCancel() {
  CEDialog::OnCancel();
}

void EventTimeDialog::OnOK() {
  if (!UpdateData()) {
    return;
  }

  CTime time(date_ctrl_.GetYear(), date_ctrl_.GetMonth(), date_ctrl_.GetDay(), time_ctrl_.GetHour(), time_ctrl_.GetMinute(), 0);

  if (description_.IsEmpty()) {
    CEHelper::GetTDFormat(&time, &description_, TRUE);
  }

  Periodicity period = Periodicity::NO_PERIODICITY;
  uint32_t value = 1;
  if (periodicity_.GetCheck()) {
    if (IsDlgButtonChecked(IDC_06_RADIO_YEAR) == BST_CHECKED) {
      period = Periodicity::YEARS;
    } else if (IsDlgButtonChecked(IDC_06_RADIO_MONTH) == BST_CHECKED) {
      period = Periodicity::MONTHS;
    } else if (IsDlgButtonChecked(IDC_06_RADIO_DAY) == BST_CHECKED) {
      value = days_count_;
      period = Periodicity::DAYS;
    } else if (IsDlgButtonChecked(IDC_06_RADIO_HOUR) == BST_CHECKED) {
      value = hours_count_;
      period = Periodicity::HOURS;
    } else if (IsDlgButtonChecked(IDC_06_RADIO_MINUTE) == BST_CHECKED) {
      value = minutes_count_;
      period = Periodicity::MINUTES;
    }
  }

  if (!event_->ConfigurePeriodicity(periodicity_.GetCheck(), period, value)) {
    return;
  }
  event_->SetAlias(alias_);
  event_->SetDescription(description_);

  event_->SetWeekDays(WeekDays::NO_WEEK_FILTER);
  if (days_of_week_.GetCheck()) {
    if (sunday_) {
      event_->SetWeekDaysFilter(WeekDays::SUNDAY, TRUE);
    }

    if (saturday_) {
      event_->SetWeekDaysFilter(WeekDays::SATURDAY, TRUE);
    }

    if (monday_) {
      event_->SetWeekDaysFilter(WeekDays::MONDAY, TRUE);
    }

    if (tuesday_) {
      event_->SetWeekDaysFilter(WeekDays::TUESDAY, TRUE);
    }

    if (wednesday_) {
      event_->SetWeekDaysFilter(WeekDays::WEDNESDAY, TRUE);
    }

    if (thursday_) {
      event_->SetWeekDaysFilter(WeekDays::THURSDAY, TRUE);
    }

    if (friday_) {
      event_->SetWeekDaysFilter(WeekDays::FRIDAY, TRUE);
    }
  }

  event_->SetActivationTime((uint64_t)time.GetTime());

  CEDialog::OnOK();
}

void EventTimeDialog::OnButtonHelp() {
  ShellExecute(GetDesktopWindow()->m_hWnd,
               _T( "open" ),
               _T( "HH.EXE" ),
               _T( "ms-its:backuptime.chm::/html/event-time-editor.html" ),
               NULL,
               SW_SHOWDEFAULT);
}
