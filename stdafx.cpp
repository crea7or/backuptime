// Document modified at : Friday, August 16, 2002 07:02:47 PM , by user : Pavel Sokolov , from computer : CREA7OR
// stdafx.cpp : source file that includes just the standard includes
//	BackUp.pch will be the pre-compiled header
//	stdafx.obj will contain the pre-compiled type information

#include "stdafx.h"

LPCORE mp_ceCore;

void NewCore()
{
  mp_ceCore = new CoreObject;
}

void DeleteCore()
{
  delete mp_ceCore;
}
