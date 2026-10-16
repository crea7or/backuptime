// Document modified at : Thursday, May 13, 2010 9:13:20 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

// file name is changed due to conflict with atl files

#include "entry.h"

class Filter : public Entry {
 public:

  Filter();
  ~Filter() override;

  Filter& operator=(const Filter& list_entry);
  Filter(const Filter& list_entry);

  EntryPointer GetNewCopy() override;
  BOOL Edit(DWORD = 0) override;

  BOOL GetListDispInfo(LVITEM* list_item) override;
  int GetImage() override;
  BOOL Match(LPCWSTR filename);
  BOOL CheckExtension(LPCWSTR ext);

  // load not required
  bool Save(picojson::object& entry_object) override;
};

using FilterPointer = Filter*;
