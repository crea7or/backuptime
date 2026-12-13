// Document modified at : Thursday, May 13, 2010 9:14:46 PM , by user : Pavel Sokolov , from computer : CREA7OR
// object_array.h: interface for the CEOArray class.
#pragma once

#include <afxtempl.h>

template<class TYPE>
class CEOArray : public CArray< TYPE, TYPE >
{
public:
  CEOArray()
  {
    m_intIterator = 0;
  }
  virtual ~CEOArray()
  {
    SelfRemoveAll();
  };
  //
  // Method:		::operator[] const
  // Parameters:	l_intIndex			the array index to access
  // Returns:		const TYPE&		reference to the element at the index
  // Author:		Russell Robinson
  // Purpose:
  //		To return an element of the array for const access.
  //
  const TYPE&	operator[]( int l_intIndex ) const
  {
    ASSERT( 0 <= l_intIndex && l_intIndex < GetSize());
    return ( GetData()[ l_intIndex ] );
  };
  //
  // Method:		::GetAt
  // Parameters:	l_intIndex			the array index to access
  // Returns:		const TYPE&		reference to the element at the index
  // Author:		Russell Robinson
  // Purpose:
  //		To return an element of the array for const access.
  //
  const TYPE&	GetAt( int l_intIndex ) const
  {
    ASSERT( 0 <= l_intIndex && l_intIndex < GetSize());
    return ( GetData()[ l_intIndex ] );
  };
  //
  // Method:		::operator[]
  // Parameters:	l_intIndex		the array index to access
  // Returns:		TYPE&		reference to the element at the index
  // Author:		Russell Robinson
  // Purpose:
  //		To return an element of the array for possible modification.
  //		This method is needed because the compiler loses the base class's method.
  //
  TYPE& operator[]( int l_intIndex )
  {
    ASSERT( 0 <= l_intIndex && l_intIndex < GetSize());
    return ( GetData()[ l_intIndex ] );
  };

  void SelfRemoveAt( int nIndex )
  {
    if ( GetSize() > nIndex )
    {
      delete GetAt( nIndex );
      RemoveAt( nIndex );
    }
  };
  void SelfRemoveAll()
  {
    while ( GetSize() > 0 )
    {
      SelfRemoveAt( 0 );
    };
  };
  TYPE GetFirst()
  {
    m_intIterator = 0;
    if ( GetSize() > 0 )
    {
      return GetAt( m_intIterator );
    }
    return NULL;
  };
  TYPE GetNext()
  {
    m_intIterator++;
    if ( GetSize() > m_intIterator )
    {
      return GetAt( m_intIterator );
    }
    return NULL;
  };
  void GetBackIterator()
  {
    if ( m_intIterator > 0 )
    {
      m_intIterator--;
    }
  };

  int MoveUp( TYPE l_typeValue )
  {
    int l_intIndex = GetIndex( l_typeValue );
    TYPE l_typeValueUp;
    if ( l_intIndex > 0 )
    {
      l_typeValueUp = GetAt( l_intIndex - 1 );
      SetAt( l_intIndex - 1, l_typeValue );
      SetAt( l_intIndex, l_typeValueUp );
    }
    return l_intIndex;
  };

  int GetIndex( TYPE l_typeIndexValue )
  {
    int l_intIndex = -1;
    TYPE l_typeValue = GetFirst();
    while ( l_typeValue != NULL )
    {
      if ( l_typeIndexValue == l_typeValue )
      {
        l_intIndex = m_intIterator;
        break;
      }
      l_typeValue = GetNext();
    };
    return l_intIndex;
  };

private:

  int m_intIterator;

};
