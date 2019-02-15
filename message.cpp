// Document modified at : Thursday, May 13, 2010 9:15:01 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"
#include "message.h"
#include "message_dialog.h"

Message::Message( LPCWSTR lp_strMessage ) : Entry( TYPE_MESSAGE )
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

Message::~Message()
{}

void Message::SetIcon( const TYPE_MESSAGE_ICON l_enIconType )
{
  m_enIconType = l_enIconType;
}

TYPE_MESSAGE_ICON Message::GetIcon()
{
  return m_enIconType;
}

LPENTRY Message::GetNewCopy()
{
  LPMESSAGE entryPtr = new Message;
  *entryPtr = *this;
  return entryPtr;
}

BOOL Message::GetListDispInfo( LVITEM* listItemPtr )
{
  BOOL result = TRUE;
  if ( listItemPtr->mask & LVIF_TEXT )
  {
    switch ( listItemPtr->iSubItem )
    {
      case 0:		// Title
        listItemPtr->pszText = LPWSTR( LPCWSTR( m_csAlias ));
        break;
      default:
        listItemPtr->pszText = LPWSTR( LPCWSTR( m_csDescription ));
    }
  }
  if ( listItemPtr->mask & LVIF_IMAGE )
  {
    listItemPtr->iImage = GetImage();
  }
  return result;
}

int Message::GetImage()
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
    case MICON_DONE:
      l_intResult = ICON_DONE;
      break;
    case MICON_FAILED:
      l_intResult = ICON_FAILED;
      break;
    case MICON_DEVICE:
      l_intResult = ICON_EVENT_DEVICE;
      break;
  };

  return l_intResult;
}

bool Message::Save( picojson::object& entryObject )
{
  Entry::Save( entryObject, ( ENTRY_FIELDS )( FIELD_ALIAS | FIELD_DESCRIPTION ));

  entryObject[ "message_time" ] = picojson::value(( int64_t )m_mfcMessageTime.GetTime());
  entryObject[ "message_icon" ] = picojson::value(( int64_t )( m_enIconType ));

  return true;
}

bool Message::Load( picojson::object& entryObject )
{
  Entry::Load( entryObject );

  m_mfcMessageTime = ( __time64_t )picojson::getInt64( entryObject, "message_time", 0 );
  m_enIconType = ( TYPE_MESSAGE_ICON )picojson::getInt64( entryObject, "message_icon", 0 );

  return true;
}

BOOL Message::Edit( DWORD )
{
  BOOL result = FALSE;
  MessageDialog l_mfcDialog( this );
  if ( l_mfcDialog.DoModal() == IDOK )
  {
    result = TRUE;
  }
  return result;
}
