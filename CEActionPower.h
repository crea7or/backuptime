// Document modified at : Wednesday, January 08, 2003 11:46:29 PM , by user : Pavel Sokolov , from computer : CREA7OR
// CEActionPower.h: interface for the CEActionPower class.
#pragma once

#include "CEAction.h"

class CEActionPower : public CEAction
{
public:
  CEActionPower();
  virtual ~CEActionPower();

  CEActionPower& operator=( const CEActionPower& l_ceAction );
  CEActionPower( const CEActionPower &l_ceAction );

  virtual BOOL Serialize( CArchive* lp_mfcArchive );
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



protected:

  BOOL m_boolHibernate;
  BOOL m_boolForce;
  UINT m_uintOperation;


};

typedef CEActionPower* LPACTIONPOWER;
