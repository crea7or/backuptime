// Document modified at : Friday, May 14, 2010 11:26:24 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CE7Zip.cpp: implementation of the CE7Zip class.
#include "stdafx.h"

// Instantiate SDK GUIDs before any COM interface headers declare them.
// clang-format off
#include "Common/MyInitGuid.h"
// clang-format on

#include "7zip/Archive/IArchive.h"
#include "7zip/Common/FileStreams.h"
#include "7zip/IPassword.h"
#include "CE7Zip.h"
#include "Common/IntToString.h"
#include "Common/StringConvert.h"
#include "Windows/DLL.h"
#include "Windows/FileDir.h"
#include "Windows/FileFind.h"
#include "Windows/FileName.h"
#include "Windows/NtCheck.h"
#include "Windows/PropVariant.h"
#include "Windows/PropVariantConversions.h"

// use another CLSIDs, if you want to support other formats (zip, rar, ...).
// {23170F69-40C1-278A-1000-000110070000}
DEFINE_GUID(CLSID_CFormat7z, 0x23170F69, 0x40C1, 0x278A, 0x10, 0x00, 0x00, 0x01, 0x10, 0x07, 0x00, 0x00);

using namespace NWindows;

typedef UINT32(WINAPI* CreateObjectFunc)(const GUID* clsID, const GUID* interfaceID, void** outObject);

struct CDirItem {
  UInt64 Size;
  FILETIME CTime;
  FILETIME ATime;
  FILETIME MTime;
  UString Name;
  UString FullPath;
  UInt32 Attrib;

  bool isDir() const {
    return (Attrib & FILE_ATTRIBUTE_DIRECTORY) != 0;
  }
};

/*

void PrintString(const UString &s)
{
  printf("%s", (LPCSTR)GetOemString(s));
}

void PrintString(const AString &s)
{
  printf("%s", (LPCSTR)s);
}

void PrintNewLine()
{
  PrintString("\n");
}

void PrintStringLn(const AString &s)
{
  PrintString(s);
  PrintNewLine();
}

void PrintError(const AString &s)
{
  PrintNewLine();
  PrintString(s);
  PrintNewLine();
}
*/

// static const wchar_t *kEmptyFileAlias = L"[Content]";

CE7Zip::CE7Zip() {
}

CE7Zip::~CE7Zip() {
}

//////////////////////////////////////////////////////////////
// Archive Creating callback class

class CArchiveUpdateCallback : public IArchiveUpdateCallback2, public ICryptoGetTextPassword2, public CMyUnknownImp {
 public:

  MY_UNKNOWN_IMP2(IArchiveUpdateCallback2, ICryptoGetTextPassword2)

  // IProgress
  STDMETHOD(SetTotal)(UInt64 size);
  STDMETHOD(SetCompleted)(const UInt64* completeValue);

  // IUpdateCallback2
  STDMETHOD(EnumProperties)(IEnumSTATPROPSTG** enumerator);
  STDMETHOD(GetUpdateItemInfo)(UInt32 index, Int32* newData, Int32* newProperties, UInt32* indexInArchive);
  STDMETHOD(GetProperty)(UInt32 index, PROPID propID, PROPVARIANT* value);
  STDMETHOD(GetStream)(UInt32 index, ISequentialInStream** inStream);
  STDMETHOD(SetOperationResult)(Int32 operationResult);
  STDMETHOD(GetVolumeSize)(UInt32 index, UInt64* size);
  STDMETHOD(GetVolumeStream)(UInt32 index, ISequentialOutStream** volumeStream);
  STDMETHOD(CryptoGetTextPassword2)(Int32* passwordIsDefined, BSTR* password);

 public:

  CRecordVector<UInt64> VolumesSizes;
  UString VolName;
  UString VolExt;

  UString DirPrefix;
  const CObjectVector<CDirItem>* DirItems;

  bool PasswordIsDefined;
  UString Password;
  bool AskPassword;

  bool m_NeedBeClosed;

  UStringVector FailedFiles;
  CRecordVector<HRESULT> FailedCodes;

  CArchiveUpdateCallback() : PasswordIsDefined(false), AskPassword(false), DirItems(0) {};

  ~CArchiveUpdateCallback() {
    Finilize();
  }

  HRESULT Finilize();

  void Init(const CObjectVector<CDirItem>* dirItems) {
    DirItems = dirItems;
    m_NeedBeClosed = false;
    FailedFiles.Clear();
    FailedCodes.Clear();
  }
};

STDMETHODIMP CArchiveUpdateCallback::SetTotal(UInt64 /* size */) {
  return S_OK;
}

STDMETHODIMP CArchiveUpdateCallback::SetCompleted(const UInt64* /* completeValue */) {
  return S_OK;
}

STDMETHODIMP CArchiveUpdateCallback::EnumProperties(IEnumSTATPROPSTG** /* enumerator */) {
  return E_NOTIMPL;
}

STDMETHODIMP CArchiveUpdateCallback::GetUpdateItemInfo(UInt32 /* index */, Int32* newData, Int32* newProperties, UInt32* indexInArchive) {
  if (newData != NULL)
    *newData = BoolToInt(true);
  if (newProperties != NULL)
    *newProperties = BoolToInt(true);
  if (indexInArchive != NULL)
    *indexInArchive = (UInt32)-1;
  return S_OK;
}

STDMETHODIMP CArchiveUpdateCallback::GetProperty(UInt32 index, PROPID propID, PROPVARIANT* value) {
  NWindows::NCOM::CPropVariant prop;

  if (propID == kpidIsAnti) {
    prop = false;
    prop.Detach(value);
    return S_OK;
  }

  {
    const CDirItem& dirItem = (*DirItems)[index];
    switch (propID) {
      case kpidPath:
        prop = dirItem.Name;
        break;
      case kpidIsDir:
        prop = dirItem.isDir();
        break;
      case kpidSize:
        prop = dirItem.Size;
        break;
      case kpidAttrib:
        prop = dirItem.Attrib;
        break;
      case kpidCTime:
        prop = dirItem.CTime;
        break;
      case kpidATime:
        prop = dirItem.ATime;
        break;
      case kpidMTime:
        prop = dirItem.MTime;
        break;
    }
  }
  prop.Detach(value);
  return S_OK;
}

HRESULT CArchiveUpdateCallback::Finilize() {
  if (m_NeedBeClosed) {
    //		PrintNewLine();
    m_NeedBeClosed = false;
  }
  return S_OK;
}

// static void GetStream2(const wchar_t *name)
//{
//	PrintString("Compressing  ");
//	if (name[0] == 0)
// name = _T("[Content]");
//	PrintString(name);
//}

STDMETHODIMP CArchiveUpdateCallback::GetStream(UInt32 index, ISequentialInStream** inStream) {
  RINOK(Finilize());

  const CDirItem& dirItem = (*DirItems)[index];
  //	GetStream2(dirItem.Name);

  if (dirItem.isDir())
    return S_OK;

  {
    CInFileStream* inStreamSpec = new CInFileStream;
    CMyComPtr<ISequentialInStream> inStreamLoc(inStreamSpec);
    UString path = DirPrefix + dirItem.FullPath;
    if (!inStreamSpec->Open(path)) {
      DWORD sysError = ::GetLastError();
      FailedCodes.Add(sysError);
      FailedFiles.Add(path);
      // if (systemError == ERROR_SHARING_VIOLATION)
      //			{
      //				PrintNewLine();
      //				PrintError("WARNING: can't open file");
      // PrintString(NError::MyFormatMessageW(systemError));
      return S_FALSE;
      //			}
      // return sysError;
    }
    *inStream = inStreamLoc.Detach();
  }
  return S_OK;
}

STDMETHODIMP CArchiveUpdateCallback::SetOperationResult(Int32 /* operationResult */) {
  m_NeedBeClosed = true;
  return S_OK;
}

STDMETHODIMP CArchiveUpdateCallback::GetVolumeSize(UInt32 index, UInt64* size) {
  if (VolumesSizes.Size() == 0)
    return S_FALSE;
  if (index >= (UInt32)VolumesSizes.Size())
    index = VolumesSizes.Size() - 1;
  *size = VolumesSizes[index];
  return S_OK;
}

STDMETHODIMP CArchiveUpdateCallback::GetVolumeStream(UInt32 index, ISequentialOutStream** volumeStream) {
  wchar_t temp[16];
  ConvertUInt32ToString(index + 1, temp);
  UString res = temp;
  while (res.Length() < 2)
    res = UString(L'0') + res;
  UString fileName = VolName;
  fileName += L'.';
  fileName += res;
  fileName += VolExt;
  COutFileStream* streamSpec = new COutFileStream;
  CMyComPtr<ISequentialOutStream> streamLoc(streamSpec);
  if (!streamSpec->Create(fileName, false))
    return ::GetLastError();
  *volumeStream = streamLoc.Detach();
  return S_OK;
}

STDMETHODIMP CArchiveUpdateCallback::CryptoGetTextPassword2(Int32* passwordIsDefined, BSTR* password) {
  if (!PasswordIsDefined) {
    if (AskPassword) {
      // You can ask real password here from user
      // Password = GetPassword(OutStream);
      // PasswordIsDefined = true;
      //			PrintError("Password is not defined");
      return E_ABORT;
    }
  }
  *passwordIsDefined = BoolToInt(PasswordIsDefined);
  return StringToBstr(Password, password);
}

BOOL CE7Zip::AddFileToArchive(LPCWSTR lp_wstrFileName, LPCWSTR lp_wstrFullPath) {
  BOOL result = FALSE;

  CDirItem di;
  UString name = lp_wstrFullPath;
  UString ustringOnlyname = lp_wstrFileName;

  NFile::NFind::CFileInfoW fi;

  if (!fi.Find(name)) {
    //		  PrintString(UString(L"Can't find file") + name);
  } else {
    di.Attrib = fi.Attrib;
    di.Size = fi.Size;
    di.CTime = fi.CTime;
    di.ATime = fi.ATime;
    di.MTime = fi.MTime;
    di.Name = ustringOnlyname;
    di.FullPath = name;
    dirItems.Add(di);
    result = TRUE;
  }
  return result;
}

BOOL CE7Zip::CloseArhive(LPCWSTR lp_wstrArchiveName, LPCWSTR library_path) {
  NWindows::NDLL::CLibrary lib;
  if (!library_path || !lib.Load(library_path)) {
    // PrintError("Can not load 7-zip library");
    return FALSE;
  }

  CreateObjectFunc createObjectFunc = (CreateObjectFunc)lib.GetProc("CreateObject");
  if (!createObjectFunc) {
    // PrintError("Can not get CreateObject");
    return FALSE;
  }

  // Validate the interface before truncating an existing output. The library
  // outlives the COM objects it creates.
  CMyComPtr<IOutArchive> outArchive;
  if (createObjectFunc(&CLSID_CFormat7z, &IID_IOutArchive, (void**)&outArchive) != S_OK || !outArchive) {
    return FALSE;
  }

  COutFileStream* outFileStreamSpec = new COutFileStream;
  CMyComPtr<IOutStream> outFileStream = outFileStreamSpec;

  if (!outFileStreamSpec->Create(lp_wstrArchiveName, true)) {
    //		PrintError("can't create archive file");
    return FALSE;
  }

  CArchiveUpdateCallback* updateCallbackSpec = new CArchiveUpdateCallback;
  CMyComPtr<IArchiveUpdateCallback2> updateCallback(updateCallbackSpec);
  updateCallbackSpec->Init(&dirItems);
  // updateCallbackSpec->PasswordIsDefined = true;
  // updateCallbackSpec->Password = L"1";


  HRESULT updateResult = outArchive->UpdateItems(outFileStream, dirItems.Size(), updateCallback);
  updateCallbackSpec->Finilize();
  if (updateResult != S_OK) {
    //		PrintError("Update Error");
    return FALSE;
  }

  //	UInt64 i;
  //	for (i = 0; i < updateCallbackSpec->FailedFiles.Size(); i++)
  //	{
  //		PrintNewLine();
  //		PrintString((UString)L"Error for file: " + updateCallbackSpec->FailedFiles[i]);
  //	}
  if (updateCallbackSpec->FailedFiles.Size() != 0) {
    return FALSE;
  }

  return TRUE;
}
