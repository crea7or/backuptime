// Document modified at : Friday, August 16, 2002 07:02:47 PM , by user : Pavel Sokolov , from computer : CREA7OR
// stdafx.cpp : source file that includes just the standard includes
//	BackUp.pch will be the pre-compiled header
//	stdafx.obj will contain the pre-compiled type information

#include "stdafx.h"

std::unique_ptr<CoreObject> core_instance;

void NewCore()
{
  core_instance.reset(new CoreObject);
}

void DeleteCore()
{
  core_instance.reset();
}
