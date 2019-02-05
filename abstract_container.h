// Document modified at : Wednesday, March 25, 2009 12:15:14 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEAbstractContainer.h: interface for the CEAbstractContainer class.
#pragma once

#include "entry.h"
#include "CEListCtrl.h"

class AbstractContainer
{
public:
  AbstractContainer();
  virtual ~AbstractContainer();

  AbstractContainer& operator=( const AbstractContainer& l_ceAbstractContainer );
  AbstractContainer( const AbstractContainer &l_ceAbstractContainer );

  LPENTRY GetFirstEntry()
  {
    return m_caEntrys.GetFirst();
  };

  LPENTRY GetNextEntry()
  {
    return m_caEntrys.GetNext();
  };

  LPENTRY GetEntry( const int l_intIndex )
  {
    return m_caEntrys[ l_intIndex ];
  };

  void GetBackIterator()
  {
    m_caEntrys.GetBackIterator();
  };

  virtual int AddEntry( const LPENTRY entryPtr )
  {
    return m_caEntrys.Add( entryPtr );
  };

  BOOL DeleteEntry( const LPENTRY entryPtr );
  BOOL DeleteEntryPlus( const LPELISTCTRL llstCtrlPtr );

  virtual BOOL EditEntry( const LPELISTCTRL llstCtrlPtr, const DWORD l_dwordValue = 0 );
  virtual int AddNew( const TYPE_ENTRY, const DWORD l_dwordValue = 0, const LPELISTCTRL llstCtrlPtr = NULL );
  virtual BOOL AddNewCopy( const LPENTRY entryPtr, const LPELISTCTRL llstCtrlPtr = NULL );
  virtual int AddAndList( const LPENTRY entryPtr, const LPELISTCTRL llstCtrlPtr = NULL );
  virtual void AddListCtrlColumns( LPELISTCTRL llstCtrlPtr, const BOOL l_boolTwoColumns = TRUE );
  virtual void AddItemsToListCtrl( const LPELISTCTRL llstCtrlPtr, const BOOL l_boolOnlyNew = FALSE );
  virtual void SetColumnsWidth( LPELISTCTRL, int = 0 ) = 0;

  int SearchBy( const LPENTRY entryPtr );
  int SearchBy( LPCTSTR lp_strAlias );
  LPENTRY GetByAlias( LPCTSTR lp_strAlias );
  LPCTSTR GetEntrysNamesList();
  virtual LPENTRY GetNew( const TYPE_ENTRY ) = 0;

  virtual BOOL Serialize( CArchive* mfcArchivePtr );

  // new serialization
  virtual bool Save( picojson::object& entryObject, const LPSTR name );
  virtual bool Load( picojson::object& entryObject, const LPSTR name );
  // new serialization

  BOOL GetUserAccess()
  {
    return m_boolUserAccess;
  };

  int GetEntriesCount()
  {
    return m_caEntrys.GetSize();
  };

  void DeleteAll()
  {
    m_caEntrys.SelfRemoveAll();
  };

  DWORD GetVersion()
  {
    return m_dwordVersion;
  };

  void SetVersion( DWORD l_dwordVersion )
  {
    m_dwordVersion = l_dwordVersion;
  };

  static BOOL IsSelectedReadOnly( const LPELISTCTRL );
  static LPENTRY GetEntryFromList( const LPELISTCTRL );
  static BOOL IsValid( AbstractContainer* );

protected:

  DWORD m_dwordVersion;
  BOOL m_boolUserAccess;
  BOOL m_boolTwoColumns;
  CEOArray < LPENTRY > m_caEntrys;
  CString m_csEntrysNamesList;

  int m_intEntry;
};

typedef AbstractContainer* LPABSTRACTCONTAINER;
