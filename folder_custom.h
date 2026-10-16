// Document modified at : Sunday, January 24, 2010 4:12:20 AM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "folder_dynamic.h"

enum class CustomFolderType : uint8_t {
  ENVIRONMENT = 0,
  REGISTRY = 1,
  EVENT_RESULT = 2,
};

class FolderCustom : public FolderDynamic {
 public:

  FolderCustom();
  ~FolderCustom() override;

  EntryPointer GetNewCopy() override;
  LPCWSTR GetAlias() override;

  CString MakePreview(
      CustomFolderType custom_type, LPCWSTR description, LPCWSTR configuration, BYTE hkey_value, EventResult* event_result = NULL);
  BOOL Edit(DWORD value = 0) override;
  int GetImage() override;
  CustomFolderType GetCustomType() const;
  void SetCustomType(const CustomFolderType type);
  BYTE GetHkey() const;
  void SetHkey(BYTE hkey);

  void SetEventData(const EventResult& value);

  bool Save(picojson::object& entry_object) override;
  bool Load(picojson::object& entry_object) override;

 protected:

  EventResult event_result_;
  CustomFolderType custom_type_;
  BYTE hkey_;
};

using FolderCustomPointer = FolderCustom*;
