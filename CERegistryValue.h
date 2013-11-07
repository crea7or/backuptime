// Document modified at : Monday, October 07, 2002 05:38:54 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CERegistryValue.h: interface for the CERegistryValue class.

#include "CERegistryItem.h"

class CERegistryValue : public CERegistryItem  
{
public:
	CERegistryValue();
	virtual ~CERegistryValue();

protected:

	DWORD m_dwordType;
	LPBYTE  mp_byteValue;
	DWORD  m_dwordValueSize;

};

/*
REG_BINARY Binary data in any form. 
REG_DWORD A 32-bit number. 
REG_SZ 
*/