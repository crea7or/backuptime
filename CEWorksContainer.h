// Document modified at : Sunday, August 11, 2002 05:10:06 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEWorksContainer.h: interface for the CEWorksContainer class.
#pragma once

#include "CEWork.h"

class CEWorksContainer
{
public:
  CEWorksContainer();
  virtual ~CEWorksContainer();

  void StartNew( const LPSCHEDULE lp_ceSchedule );
  void FreeMemory();
  int GetSize();

protected:

  static UINT StartTheThread( LPVOID lp_voidWork );

  CECriticalSection m_ccCriticalSection;
  CEOArray < LPWORK > m_caWorks;

};

typedef CEWorksContainer* LPWORKSCONTAINER;