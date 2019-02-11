// Document modified at : Thursday, May 13, 2010 9:18:29 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"
#include "event.h"

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

Event::Event( TYPE_ENTRY entryType ) : Entry( entryType )
{
  Core()->GetLanguage()->GetString( 0x80, BYTE( entryType + 0 ), &m_csAlias );
  Core()->GetLanguage()->GetString( 0x80, BYTE( entryType + 1 ), &m_csDescription );
}

Event::~Event()
{}

BOOL Event::GetListDispInfo( LVITEM* listItemPtr )
{
  BOOL result = FALSE;
  if ( listItemPtr->mask & LVIF_TEXT )
  {
    switch ( listItemPtr->iSubItem )
    {
      case 0:		// Title
        listItemPtr->pszText = LPTSTR( LPCTSTR( m_csAlias ));
        break;
      case 1:		// Descr
        listItemPtr->pszText = LPTSTR( LPCTSTR( m_csDescription ));
        break;
    }
  }
  return result;
}

void Event::SetLastActivationTime( const CompactTime& time )
{
  lastActivationTime = time;
}

CompactTime Event::GetLastActivationTime() const
{
  return lastActivationTime;
}


bool Event::Save( picojson::object& entryObject )
{
  Entry::Save( entryObject );

  entryObject[ "last_activation_time" ] = picojson::value( ( int64_t )lastActivationTime.GetInMinutes());

  return true;
}

bool Event::Load( picojson::object& entryObject )
{
  Entry::Load( entryObject );

  lastActivationTime.SetFromMinutes( ( uint64_t )picojson::getInt64( entryObject, "last_activation_time", 0 ));

  return true;
}


void Event::FillResult( EVENT_RESULT& triggerResult )
{
  triggerResult.type = TYPE_EVENT_SYSTEM;
  triggerResult.time = lastActivationTime;
  triggerResult.eventName = GetAlias();
}
