// Document modified at : Monday, November 27, 2006 04:48:15 PM , by user : Pavel Sokolov , from computer : CREA7OR
// multimedia_timer.cpp: implementation of the CEMMtimer class.
#include "stdafx.h"
#include "multimedia_timer.h"

#pragma message( "Linking Winmm.lib" )
#pragma comment( lib, "Winmm.lib" )

#ifdef _DEBUG
#undef THIS_FILE
static char THIS_FILE[] = __FILE__;
#define new DEBUG_NEW
#endif

CEMMtimer::CEMMtimer()
{
  timeGetDevCaps( &l_stResolution, sizeof( TIMECAPS ));
  timeBeginPeriod( 1 );
}

CEMMtimer::~CEMMtimer()
{
  timeEndPeriod( 1 );
}
