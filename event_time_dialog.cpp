// Document modified at : Sunday, January 24, 2010 4:03:06 AM , by user : Pavel Sokolov , from computer : CREA7OR
// EventTimeDialog.cpp : implementation file
#include "stdafx.h"
#include "resource.h"
#include "event_time_dialog.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#endif

#define THIS_WND	0x06

DWORD gControls006[] =
{
  0x0600, IDC_06_STATIC_00,
  0x0200, IDOK,
  0x0201, IDCANCEL,
  0x0202, IDC_06_STATIC_03,
  0x0203, IDC_06_STATIC_04,
  0x0601, IDC_06_STATIC_01,
  0x0602, IDC_06_STATIC_02,
  0x0603, IDC_06_CHECK_PERIODICITY,
  0x0604, IDC_06_RADIO_YEAR,
  0x0605, IDC_06_RADIO_MONTH,
  0x0606, IDC_06_RADIO_DAY,
  0x0607, IDC_06_RADIO_HOUR,
  0x0608, IDC_06_RADIO_MINUTE,
  0x0609, IDC_06_CHECK_DAYOFWEEK,
  0x060A, IDC_06_CHECK_WEEK_SUNDAY,
  0x060B, IDC_06_CHECK_WEEK_MONDAY,
  0x060C, IDC_06_CHECK_WEEK_TUESDAY,
  0x060D, IDC_06_CHECK_WEEK_WEDNESDAY,
  0x060E, IDC_06_CHECK_WEEK_THURSDAY,
  0x060F, IDC_06_CHECK_WEEK_FRIDAY,
  0x0610, IDC_06_CHECK_WEEK_SATURDAY,
  0
};

DWORD gToolTips006[] =
{
  0xA000, IDC_06_BUTTON_HELP,
  0
};

EventTimeDialog::EventTimeDialog( LPEVENTTIME eventPtr, CWnd* pParent ) : CEDialog( EventTimeDialog::IDD, pParent )
{
  mp_dwordToolTips = gToolTips006;
  mp_ceEvent = eventPtr;
  //{{AFX_DATA_INIT( EventTimeDialog )
  m_mfcTimeCtrl = 0;
  m_mfcDateCtrl = 0;
  //}}AFX_DATA_INIT
  m_csAlias = mp_ceEvent->GetAlias();
  m_csDescription = mp_ceEvent->GetDescription();
  m_csOldAlias = m_csAlias;

  m_mfcTimeCtrl = mp_ceEvent->GetActivationTime().GetInMinutes() * 60;
  m_mfcDateCtrl = mp_ceEvent->GetActivationTime().GetInMinutes() * 60;

  m_boolFriday = mp_ceEvent->GetWeekDaysFilter( WEEK_DAYS::FRIDAY );
  m_boolMonday = mp_ceEvent->GetWeekDaysFilter( WEEK_DAYS::MONDAY );
  m_boolSunday = mp_ceEvent->GetWeekDaysFilter( WEEK_DAYS::SUNDAY );
  m_boolSaturday = mp_ceEvent->GetWeekDaysFilter( WEEK_DAYS::SATURDAY );
  m_boolThursday = mp_ceEvent->GetWeekDaysFilter( WEEK_DAYS::THURSDAY );
  m_boolTuesday = mp_ceEvent->GetWeekDaysFilter( WEEK_DAYS::TUESDAY );
  m_boolWednesday = mp_ceEvent->GetWeekDaysFilter( WEEK_DAYS::WEDNESDAY );

  m_intDaysCount = mp_ceEvent->GetPeriodicityValue();
  m_intHoursCount = mp_ceEvent->GetPeriodicityValue();
  m_intMinutesCount = mp_ceEvent->GetPeriodicityValue();
}

void EventTimeDialog::DoDataExchange( CDataExchange* pDX )
{
  CEDialog::DoDataExchange( pDX );
  //{{AFX_DATA_MAP( EventTimeDialog )
  DDX_Control( pDX, IDC_06_BUTTON_HELP, m_ctrlButtonHelp06 );
  DDX_Control( pDX, IDC_06_TIMEPICKER, m_mfcDateTimeCtrl );
  DDX_Control( pDX, IDC_06_CHECK_PERIODICITY, m_ctrlPeriodicity );
  DDX_Control( pDX, IDC_06_CHECK_DAYOFWEEK, m_ctrlDaysOfWeek );
  DDX_Text( pDX, IDC_EDIT_ALIAS, m_csAlias );
  DDX_Text( pDX, IDC_EDIT_DESCRIPTION, m_csDescription );
  DDX_Check( pDX, IDC_06_CHECK_WEEK_FRIDAY, m_boolFriday );
  DDX_Check( pDX, IDC_06_CHECK_WEEK_MONDAY, m_boolMonday );
  DDX_Check( pDX, IDC_06_CHECK_WEEK_SUNDAY, m_boolSunday );
  DDX_Check( pDX, IDC_06_CHECK_WEEK_SATURDAY, m_boolSaturday );
  DDX_Check( pDX, IDC_06_CHECK_WEEK_THURSDAY, m_boolThursday );
  DDX_Check( pDX, IDC_06_CHECK_WEEK_TUESDAY, m_boolTuesday );
  DDX_Check( pDX, IDC_06_CHECK_WEEK_WEDNESDAY, m_boolWednesday );
  DDX_DateTimeCtrl( pDX, IDC_06_TIMEPICKER, m_mfcTimeCtrl );
  DDX_DateTimeCtrl( pDX, IDC_06_DATEPICKER, m_mfcDateCtrl );
  DDX_Text( pDX, IDC_06_EDIT_DAYS_COUNT, m_intDaysCount );
  DDV_MinMaxInt( pDX, m_intDaysCount, 1, 65000 );
  DDX_Text( pDX, IDC_06_EDIT_HOURS_COUNT, m_intHoursCount );
  DDV_MinMaxInt( pDX, m_intHoursCount, 1, 65000 );
  DDX_Text( pDX, IDC_06_EDIT_MINUTES_COUNT, m_intMinutesCount );
  DDV_MinMaxInt( pDX, m_intMinutesCount, 1, 65000 );
  //}}AFX_DATA_MAP
}


BEGIN_MESSAGE_MAP( EventTimeDialog, CEDialog )
  //{{AFX_MSG_MAP( EventTimeDialog )
  ON_NOTIFY( DTN_DATETIMECHANGE, IDC_06_TIMEPICKER, TimePickerChange )
  ON_BN_CLICKED( IDC_06_BUTTON_HELP, OnButtonHelp )
  //}}AFX_MSG_MAP
END_MESSAGE_MAP()


BOOL EventTimeDialog::OnInitDialog()
{
  CEDialog::OnInitDialog();

  Core()->GetLanguage()->OnInitWindow( this, gControls006 );

  m_ctrlPeriodicity.Init();
  m_ctrlDaysOfWeek.Init();
  m_ctrlPeriodicity.SetCheck( mp_ceEvent->GetPeriodicity() != PERIODICITY::NO_PERIODICITY );
  m_ctrlDaysOfWeek.SetCheck( mp_ceEvent->GetWeekDays() != WEEK_DAYS::NO_WEEK_FILTER );

  int l_intCheckButton = 0;
  switch ( mp_ceEvent->GetPeriodicity() )
  {
    case PERIODICITY::MONTHS:
      l_intCheckButton = IDC_06_RADIO_MONTH;
      break;
    case PERIODICITY::DAYS:
      l_intCheckButton = IDC_06_RADIO_DAY;
      break;
    case PERIODICITY::HOURS:
      l_intCheckButton = IDC_06_RADIO_HOUR;
      break;
    case PERIODICITY::MINUTES:
      l_intCheckButton = IDC_06_RADIO_MINUTE;
      break;
    case PERIODICITY::YEARS:
      l_intCheckButton = IDC_06_RADIO_YEAR;
      break;
  };
  if ( l_intCheckButton != 0 )
  {
    CheckRadioButton( IDC_06_RADIO_DAY, IDC_06_RADIO_YEAR, l_intCheckButton );
  }

  ZeroSeconds();

  m_ctrlButtonHelp06.SetIcon( IDI_ICON_HELP_SMALL );

  return TRUE;
}

void EventTimeDialog::OnCancel()
{
  CEDialog::OnCancel();
}

void EventTimeDialog::OnOK()
{
  UpdateData();

  CTime l_mfcTime( m_mfcDateCtrl.GetYear(), m_mfcDateCtrl.GetMonth(), m_mfcDateCtrl.GetDay(), m_mfcTimeCtrl.GetHour(), m_mfcTimeCtrl.GetMinute(), 0 );

  if ( m_csAlias.IsEmpty())
  {
    CEHelper::GetTDFormat( &l_mfcTime, &m_csAlias, TRUE );
  }

  mp_ceEvent->SetAlias( m_csAlias );
  mp_ceEvent->SetDescription( m_csDescription );

  if ( m_ctrlPeriodicity.GetCheck() )
  {
    if ( IsDlgButtonChecked( IDC_06_RADIO_YEAR ) == BST_CHECKED )
    {
      mp_ceEvent->SetPeriodicityValue( 1 );
      mp_ceEvent->SetSelectedPeriodicity( PERIODICITY::YEARS );
    }
    else if ( IsDlgButtonChecked( IDC_06_RADIO_MONTH ) == BST_CHECKED )
    {
      mp_ceEvent->SetPeriodicityValue( 1 );
      mp_ceEvent->SetSelectedPeriodicity( PERIODICITY::MONTHS );
    }
    else if ( IsDlgButtonChecked( IDC_06_RADIO_DAY ) == BST_CHECKED )
    {
      mp_ceEvent->SetPeriodicityValue( m_intDaysCount );
      mp_ceEvent->SetSelectedPeriodicity( PERIODICITY::DAYS );
    }
    else if ( IsDlgButtonChecked( IDC_06_RADIO_HOUR ) == BST_CHECKED )
    {
      mp_ceEvent->SetPeriodicityValue( m_intHoursCount );
      mp_ceEvent->SetSelectedPeriodicity( PERIODICITY::HOURS );
    }
    else if ( IsDlgButtonChecked( IDC_06_RADIO_MINUTE ) == BST_CHECKED )
    {
      mp_ceEvent->SetPeriodicityValue( m_intMinutesCount );
      mp_ceEvent->SetSelectedPeriodicity( PERIODICITY::MINUTES );
    }
  }

  mp_ceEvent->SetWeekDays( WEEK_DAYS::NO_WEEK_FILTER );
  if ( m_ctrlDaysOfWeek.GetCheck() )
  {
    if ( m_boolSunday )
    {
      mp_ceEvent->SetWeekDaysFilter( WEEK_DAYS::SUNDAY, TRUE );
    }

    if ( m_boolSaturday )
    {
      mp_ceEvent->SetWeekDaysFilter( WEEK_DAYS::SATURDAY, TRUE );
    }

    if ( m_boolMonday )
    {
      mp_ceEvent->SetWeekDaysFilter( WEEK_DAYS::MONDAY, TRUE );
    }

    if ( m_boolTuesday )
    {
      mp_ceEvent->SetWeekDaysFilter( WEEK_DAYS::TUESDAY, TRUE );
    }

    if ( m_boolWednesday )
    {
      mp_ceEvent->SetWeekDaysFilter( WEEK_DAYS::WEDNESDAY, TRUE );
    }

    if ( m_boolThursday )
    {
      mp_ceEvent->SetWeekDaysFilter( WEEK_DAYS::THURSDAY, TRUE );
    }

    if ( m_boolFriday )
    {
      mp_ceEvent->SetWeekDaysFilter( WEEK_DAYS::FRIDAY, TRUE );
    }
  }

  mp_ceEvent->SetActivationTime( ( uint64_t )l_mfcTime.GetTime() );

  /*
  mp_ceEvent->SetPereodicityFilter( m_ctrlPeriodicity.GetCheck());
  mp_ceEvent->SetDaysOfWeekFilter( m_ctrlDaysOfWeek.GetCheck());

  mp_ceEvent->SetFridayFilter( m_boolFriday );
  mp_ceEvent->SetMondayFilter( m_boolMonday );
  mp_ceEvent->SetSundayFilter( m_boolSunday );
  mp_ceEvent->SetSaturdayFilter( m_boolSaturday );
  mp_ceEvent->SetThursdayFilter( m_boolThursday );
  mp_ceEvent->SetTuesdayFilter( m_boolTuesday );
  mp_ceEvent->SetWednesdayFilter( m_boolWednesday );
  mp_ceEvent->SetDaysCountFilter( m_intDaysCount );
  mp_ceEvent->SetHoursCountFilter( m_intHoursCount );
  mp_ceEvent->SetMinutesCountFilter( m_intMinutesCount );


  mp_ceEvent->SetPereodicitySelectionFilter( m_intPereodicitySelection );
  mp_ceEvent->SetActivationTime( &l_mfcTime );
  */


  CEDialog::OnOK();
  //	}
  //	else
  //	{
  //		Core()->GetLanguage()->Warning( BYTE( 0x03 ));
  //	}
}

void EventTimeDialog::TimePickerChange( NMHDR* /*pNMHDR*/, LRESULT* pResult )
{
  ZeroSeconds();
  *pResult = 0;
}

void EventTimeDialog::ZeroSeconds()
{
  SYSTEMTIME l_stSysTime;
  m_mfcDateTimeCtrl.GetTime( &l_stSysTime );
  if ( l_stSysTime.wSecond != 0 )
  {
    l_stSysTime.wSecond = 0;
    m_mfcDateTimeCtrl.SetTime( &l_stSysTime );
  }
}

void EventTimeDialog::OnButtonHelp()
{
  ShellExecute( GetDesktopWindow()->m_hWnd, _T( "open" ), _T( "HH.EXE" ), _T( "ms-its:backuptime.chm::/html/event-time-editor.html" ), NULL, SW_SHOWDEFAULT );
}
