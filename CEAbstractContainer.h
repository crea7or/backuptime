// Document modified at : Wednesday, March 25, 2009 12:15:14 AM , by user : Pavel Sokolov , from computer : CREA7OR
// CEAbstractContainer.h: interface for the CEAbstractContainer class.
#pragma once

#include "CEEntry.h"
#include "CEListCtrl.h"

class CEAbstractContainer
{
public:
  CEAbstractContainer( const char* name );
  virtual ~CEAbstractContainer();

  CEAbstractContainer& operator=( const CEAbstractContainer& l_ceAbstractContainer );
  CEAbstractContainer( const CEAbstractContainer &l_ceAbstractContainer );

  std::string GetObjectName() const
  {
    return objectName;
  }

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

  virtual int AddEntry( const LPENTRY lp_ceEntry )
  {
    return m_caEntrys.Add( lp_ceEntry );
  };

  BOOL DeleteEntry( const LPENTRY lp_ceEntry );
  BOOL DeleteEntryPlus( const LPELISTCTRL lp_ceListCtrl );

  virtual BOOL EditEntry( const LPELISTCTRL lp_ceListCtrl, const DWORD l_dwordValue = 0 );
  virtual int AddNew( const TYPE_ENTRY, const DWORD l_dwordValue = 0, const LPELISTCTRL lp_ceListCtrl = NULL );
  virtual BOOL AddNewCopy( const LPENTRY lp_ceEntry, const LPELISTCTRL lp_ceListCtrl = NULL );
  virtual int AddAndList( const LPENTRY lp_ceEntry, const LPELISTCTRL lp_ceListCtrl = NULL );
  virtual void AddListCtrlColumns( LPELISTCTRL lp_ceListCtrl, const BOOL l_boolTwoColumns = TRUE );
  virtual void AddItemsToListCtrl( const LPELISTCTRL lp_ceListCtrl, const BOOL l_boolOnlyNew = FALSE );
  virtual void SetColumnsWidth( LPELISTCTRL, int = 0 ) = 0;

  int SearchBy( const LPENTRY lp_ceEntry );
  int SearchBy( LPCTSTR lp_strAlias );
  LPENTRY GetByAlias( LPCTSTR lp_strAlias );
  LPCTSTR GetEntrysNamesList();
  virtual LPENTRY GetNew( const TYPE_ENTRY ) = 0;

  virtual BOOL Serialize( CArchive* lp_mfcArchive );

  // new serialization
  virtual bool Load( picojson::array& jsonArray );
  virtual bool Save( picojson::array& jsonArray );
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
  static BOOL IsValid( CEAbstractContainer* );

protected:

  DWORD m_dwordVersion;
  BOOL m_boolUserAccess;
  BOOL m_boolTwoColumns;
  CEOArray < LPENTRY > m_caEntrys;
  CString m_csEntrysNamesList;

  const std::string objectName;

  int m_intEntry;
};

typedef CEAbstractContainer* LPABSTRACTCONTAINER;
