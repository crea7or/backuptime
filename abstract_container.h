// Document modified at : Wednesday, March 25, 2009 12:15:14 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEAbstractContainer.h: interface for the CEAbstractContainer class.
#pragma once

#include "entry.h"
#include "list_control.h"

class AbstractContainer
{
public:
  AbstractContainer();
  virtual ~AbstractContainer();

  AbstractContainer& operator=( const AbstractContainer& l_ceAbstractContainer );
  AbstractContainer( const AbstractContainer &l_ceAbstractContainer );

  LPENTRY GetFirstEntry()
  {
    return entries.GetFirst();
  };

  LPENTRY GetNextEntry()
  {
    return entries.GetNext();
  };

  LPENTRY GetEntry( const int l_intIndex )
  {
    return entries[ l_intIndex ];
  };

  void GetBackIterator()
  {
    entries.GetBackIterator();
  };

  virtual int AddEntry( const LPENTRY entryPtr )
  {
    const int index = CheckedAppendIndex(entries.GetSize());
    entries.Add(entryPtr);
    return index;
  };

  BOOL DeleteEntry( const LPENTRY entryPtr );
  BOOL DeleteEntryPlus( const LPELISTCTRL listCtrlPtr );

  virtual BOOL EditEntry( const LPELISTCTRL listCtrlPtr, const DWORD l_dwordValue = 0 );
  virtual int AddNew( const TYPE_ENTRY, const DWORD l_dwordValue = 0, const LPELISTCTRL listCtrlPtr = NULL );
  virtual BOOL AddNewCopy( const LPENTRY entryPtr, const LPELISTCTRL listCtrlPtr = NULL );
  virtual int AddAndList( const LPENTRY entryPtr, const LPELISTCTRL listCtrlPtr = NULL );
  virtual void AddListCtrlColumns( LPELISTCTRL listCtrlPtr, const BOOL twoColumns = TRUE );
  virtual void AddItemsToListCtrl( const LPELISTCTRL listCtrlPtr, const BOOL l_boolOnlyNew = FALSE );
  virtual void SetColumnsWidth( LPELISTCTRL, int = 0 ) = 0;

  int SearchBy( const LPENTRY entryPtr );
  int SearchBy( LPCWSTR lp_strAlias );
  LPENTRY GetByAlias( LPCWSTR lp_strAlias );
  LPCWSTR GetEntrysNamesList();
  virtual LPENTRY GetNew( const TYPE_ENTRY ) = 0;

  virtual bool Save( picojson::object& entryObject, const LPSTR name );
  virtual bool Load( picojson::object& entryObject, const LPSTR name );

  BOOL GetUserAccess()
  {
    return m_boolUserAccess;
  };

  int GetEntriesCount() const
  {
    return CheckedEntryCount(entries.GetSize());
  };

  void DeleteAll()
  {
    entries.SelfRemoveAll();
  };

  static BOOL IsSelectedReadOnly( const LPELISTCTRL );
  static LPENTRY GetEntryFromList( const LPELISTCTRL );
  static BOOL IsValid( AbstractContainer* );

protected:

  // The public API and UI indices are int even though MFC sizes are INT_PTR.
  static int CheckedEntryCount(INT_PTR count);
  static int CheckedAppendIndex(INT_PTR count);

  BOOL m_boolUserAccess;
  BOOL m_boolTwoColumns;
  CEOArray < LPENTRY > entries;
  CString m_csEntrysNamesList;

  int m_intEntry;
};

typedef AbstractContainer* LPABSTRACTCONTAINER;
