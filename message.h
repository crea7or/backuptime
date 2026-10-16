// Document modified at : Thursday, May 13, 2010 9:15:03 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "entry.h"

enum MessageIconType {
  MICON_INFO = 0,
  MICON_QUESTION = 1,
  MICON_WARNING = 2,
  MICON_ERROR = 3,
  MICON_DONE = 4,
  MICON_FAILED = 5,
  MICON_DEVICE = 6,
};

class Message : public Entry {
 public:

  Message(LPCWSTR message_text = NULL);
  ~Message() override;

  EntryPointer GetNewCopy() override;

  BOOL Edit(DWORD) override;

  BOOL GetListDispInfo(LVITEM* list_item) override;
  int GetImage() override;

  void SetIcon(const MessageIconType);
  MessageIconType GetIcon();

  bool Save(picojson::object& entry_object) override;
  bool Load(picojson::object& entry_object) override;

 protected:

  CTime message_time_;
  MessageIconType icon_type_;
};

using MessagePointer = Message*;
