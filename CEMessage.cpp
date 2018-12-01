// Document modified at : Thursday, May 13, 2010 9:15:01 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEMessage.cpp: implementation of the CEMessage class.
#include "stdafx.h"
#include "CEMessage.h"
#include "CEMessageDlg.h"

CEMessage::CEMessage( LPCTSTR lp_strMessage ) : CEEntry( TYPE_MESSAGE )
{
  if ( lp_strMessage != NULL )
  {
    m_csDescription = lp_strMessage;
    m_mfcMessageTime = CTime::GetCurrentTime();
    CEHelper::GetTDFormat( &m_mfcMessageTime, &m_csAlias );
  }
  m_enIconType = MICON_INFO;
  m_boolReadOnly = TRUE;
}

CEMessage::~CEMessage()
{}

CEMessage& CEMessage::operator=( const CEMessage& l_ceMessage )
{
  CEEntry::operator = ( l_ceMessage );
  return *this;
}

CEMessage::CEMessage( const CEMessage &l_ceMessage )
{
  *this = l_ceMessage;
}

void CEMessage::SetIcon( const TYPE_MESSAGE_ICON l_enIconType )
{
  m_enIconType = l_enIconType;
}

TYPE_MESSAGE_ICON CEMessage::GetIcon()
{
  return m_enIconType;
}

LPENTRY CEMessage::GetNewCopy()
{
  LPMESSAGE lp_ceEntry = new CEMessage;
  *lp_ceEntry = *this;
  return lp_ceEntry;
}

BOOL CEMessage::GetListDispInfo( LVITEM* lp_mfcListItem )
{
  BOOL l_boolResult = TRUE;
  if ( lp_mfcListItem->mask & LVIF_TEXT )
  {
    switch ( lp_mfcListItem->iSubItem )
    {
      case 0:		// Title
        lp_mfcListItem->pszText = LPTSTR( LPCTSTR( m_csAlias ));
        break;
      default:
        lp_mfcListItem->pszText = LPTSTR( LPCTSTR( m_csDescription ));
    }
  }
  if ( lp_mfcListItem->mask & LVIF_IMAGE )
  {
    lp_mfcListItem->iImage = GetImage();
  }
  return l_boolResult;
}

int CEMessage::GetImage()
{
  int l_intResult = ICON_INFO;
  switch ( m_enIconType )
  {
    case MICON_QUESTION:
      l_intResult = ICON_QUESTION;
      break;
    case MICON_WARNING:
      l_intResult = ICON_WARNING;
      break;
    case MICON_ERROR:
      l_intResult = ICON_ERROR;
      break;
  };
  return l_intResult;
}

BOOL CEMessage::Serialize( CArchive* lp_mfcArchive )
{
  BOOL l_boolResult = TRUE;
  BYTE l_byteValue;
  CEEntry::Serialize( lp_mfcArchive );
  if ( lp_mfcArchive->IsStoring())
  {
    l_byteValue = BYTE( m_enIconType );
    *lp_mfcArchive << l_byteValue;
    *lp_mfcArchive << m_mfcMessageTime;
  }
  else
  {
    *lp_mfcArchive >> l_byteValue;
    m_enIconType = TYPE_MESSAGE_ICON( l_byteValue );
    *lp_mfcArchive >> m_mfcMessageTime;
  }
  return l_boolResult;
}

bool CEMessage::Save( picojson::object& entryObject )
{
  CEEntry::Save( entryObject, ( ENTRY_FIELDS )( FIELD_ALIAS | FIELD_DESCRIPTION ));

  entryObject[ "message_time" ] = picojson::value(( int64_t )m_mfcMessageTime.GetTime());
  entryObject[ "message_icon" ] = picojson::value(( int64_t )( m_enIconType ));

  return true;
}

bool CEMessage::Load( picojson::object& entryObject )
{
  CEEntry::Load( entryObject );

  m_mfcMessageTime = ( __time64_t )picojson::getInt64( entryObject, "message_time", 0 );
  m_enIconType = ( TYPE_MESSAGE_ICON )picojson::getInt64( entryObject, "message_icon", 0 );

  return true;
}

BOOL CEMessage::Edit( DWORD )
{
  BOOL l_boolResult = FALSE;
  CEMessageDlg l_mfcDialog( this );
  if ( l_mfcDialog.DoModal() == IDOK )
  {
    l_boolResult = TRUE;
  }
  return l_boolResult;
}
