// Document modified at : Wednesday, January 08, 2003 11:46:29 PM , by user : Pavel Sokolov , from computer : CREA7OR
#pragma once

#include "action.h"

class ActionPower : public Action
{
public:
  ActionPower();
  virtual ~ActionPower();

  ActionPower& operator=( const ActionPower& actionObject );
  ActionPower( const ActionPower &actionObject );

  LPENTRY GetNewCopy();

  virtual BOOL StartAction();
  virtual BOOL Edit( DWORD );

  BOOL IsHibernate()
  {
    return m_boolHibernate;
  };
  BOOL IsForce()
  {
    return m_boolForce;
  };
  UINT GetOperation()
  {
    return m_uintOperation;
  };

  void SetHibernate( BOOL l_boolHibernate )
  {
    m_boolHibernate = l_boolHibernate;
  };
  void SetForce( BOOL l_boolForce )
  {
    m_boolForce = l_boolForce;
  };
  void SetOperation( UINT l_uintOperation )
  {
    m_uintOperation = l_uintOperation;
  };

  virtual BOOL Serialize( CArchive* mfcArchivePtr );
  virtual bool Save( picojson::object& entryObject );
  virtual bool Load( picojson::object& entryObject );

protected:

  BOOL m_boolHibernate;
  BOOL m_boolForce;
  UINT m_uintOperation;


};

typedef ActionPower* LPACTIONPOWER;
