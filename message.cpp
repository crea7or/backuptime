// Document modified at : Thursday, May 13, 2010 9:15:01 PM , by user : Pavel Sokolov , from computer : CREA7OR
#include "stdafx.h"

#include "message.h"

#include "message_dialog.h"

Message::Message(LPCWSTR message_text) : Entry(TYPE_MESSAGE) {
  if (message_text != NULL) {
    description_ = message_text;
    message_time_ = CTime::GetCurrentTime();
    CEHelper::GetTDFormat(&message_time_, &alias_);
  }
  icon_type_ = MICON_INFO;
  read_only_ = TRUE;
}

Message::~Message() {
}

void Message::SetIcon(const MessageIconType icon_type) {
  icon_type_ = icon_type;
}

MessageIconType Message::GetIcon() {
  return icon_type_;
}

EntryPointer Message::GetNewCopy() {
  MessagePointer entry = new Message;
  *entry = *this;
  return entry;
}

BOOL Message::GetListDispInfo(LVITEM* list_item) {
  BOOL result = TRUE;
  if (list_item->mask & LVIF_TEXT) {
    switch (list_item->iSubItem) {
      case 0:  // Title
        list_item->pszText = LPWSTR(LPCWSTR(alias_));
        break;
      default:
        list_item->pszText = LPWSTR(LPCWSTR(description_));
    }
  }
  if (list_item->mask & LVIF_IMAGE) {
    list_item->iImage = GetImage();
  }
  return result;
}

int Message::GetImage() {
  int result = ICON_INFO;
  switch (icon_type_) {
    case MICON_QUESTION:
      result = ICON_QUESTION;
      break;
    case MICON_WARNING:
      result = ICON_WARNING;
      break;
    case MICON_ERROR:
      result = ICON_ERROR;
      break;
    case MICON_DONE:
      result = ICON_DONE;
      break;
    case MICON_FAILED:
      result = ICON_FAILED;
      break;
    case MICON_DEVICE:
      result = ICON_EVENT_DEVICE;
      break;
  };

  return result;
}

bool Message::Save(picojson::object& entry_object) {
  if (!Entry::Save(entry_object, (EntryFields)(FIELD_ALIAS | FIELD_DESCRIPTION))) {
    return false;
  }

  entry_object["message_time"] = picojson::value((int64_t)message_time_.GetTime());
  entry_object["message_icon"] = picojson::value((int64_t)(icon_type_));

  return true;
}

bool Message::Load(picojson::object& entry_object) {
  if (!Entry::Load(entry_object)) {
    return false;
  }

  message_time_ = (__time64_t)picojson::getInt64(entry_object, "message_time", 0);
  icon_type_ = (MessageIconType)picojson::getInt64(entry_object, "message_icon", 0);

  return true;
}

BOOL Message::Edit(DWORD) {
  BOOL result = FALSE;
  MessageDialog dialog(this);
  if (dialog.DoModal() == IDOK) {
    result = TRUE;
  }
  return result;
}
