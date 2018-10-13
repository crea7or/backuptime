// Document modified at : Sunday, October 16, 2016 2:16:40 AM , by user : Pavel , from computer : CREA7OR

#pragma once

////////////////////////////
#pragma pack(push,1)
typedef struct NET_BIT_FLAGS
{
  NET_BIT_FLAGS()
  {
    m_unBitFlags.m_dwordBitFlags = 0;
  }

  union
  {
    struct
    {
      BYTE m_byteFlagsOne;
      BYTE m_byteFlagsTwo;
      BYTE m_byteFlagsThree;
      BYTE m_byteFlagsFour;
    } m_unBitByteFlags;
    DWORD m_dwordBitFlags;
  }m_unBitFlags;


  // Implementation


  // Flags
  DWORD GetFlags()
  {
    return m_unBitFlags.m_dwordBitFlags;
  }
  void SetFlags( DWORD l_dwordFlags )
  {
    m_unBitFlags.m_dwordBitFlags = l_dwordFlags;
  }
  BOOL GetFlag( DWORD l_dwordFlag )
  {
    if ( ( m_unBitFlags.m_dwordBitFlags &  l_dwordFlag ) > 0 )
    {
      return TRUE;
    }
    else
    {
      return FALSE;
    }
  };
  void SetFlag( DWORD l_dwordFlag, BOOL l_boolSet )
  {
    if ( l_boolSet )
    {
      m_unBitFlags.m_dwordBitFlags |= l_dwordFlag;
    }
    else
    {
      m_unBitFlags.m_dwordBitFlags &= ~l_dwordFlag;
    }
  };

  BYTE GetByteFlags()
  {
    return m_unBitFlags.m_unBitByteFlags.m_byteFlagsOne;
  }
  void SetByteFlags( BYTE l_byteFlag )
  {
    m_unBitFlags.m_unBitByteFlags.m_byteFlagsOne = l_byteFlag;
  }
  BOOL GetByteFlag( BYTE l_byteFlag )
  {
    if ( ( m_unBitFlags.m_unBitByteFlags.m_byteFlagsOne &  l_byteFlag ) > 0 )
    {
      return TRUE;
    }
    else
    {
      return FALSE;
    }
  };
  void SetByteFlag( BYTE l_byteFlag, BOOL l_boolSet )
  {
    if ( l_boolSet )
    {
      m_unBitFlags.m_unBitByteFlags.m_byteFlagsOne |= l_byteFlag;
    }
    else
    {
      m_unBitFlags.m_unBitByteFlags.m_byteFlagsOne &= ~l_byteFlag;
    }
  };

  BYTE GetByteFlagOne()
  {
    return m_unBitFlags.m_unBitByteFlags.m_byteFlagsOne;
  }
  BYTE GetByteFlagTwo()
  {
    return m_unBitFlags.m_unBitByteFlags.m_byteFlagsTwo;
  }
  BYTE GetByteFlagThree()
  {
    return m_unBitFlags.m_unBitByteFlags.m_byteFlagsThree;
  }
  BYTE GetByteFlagFour()
  {
    return m_unBitFlags.m_unBitByteFlags.m_byteFlagsFour;
  }

  void SetByteFlagOne( BYTE l_byteFlagsOne )
  {
    m_unBitFlags.m_unBitByteFlags.m_byteFlagsOne = l_byteFlagsOne;
  }
  void SetByteFlagTwo( BYTE l_byteFlagsTwo )
  {
    m_unBitFlags.m_unBitByteFlags.m_byteFlagsTwo = l_byteFlagsTwo;
  }
  void SetByteFlagThree( BYTE l_byteFlagsThree )
  {
    m_unBitFlags.m_unBitByteFlags.m_byteFlagsThree = l_byteFlagsThree;
  }
  void SetByteFlagFour( BYTE l_byteFlagsFour )
  {
    m_unBitFlags.m_unBitByteFlags.m_byteFlagsFour = l_byteFlagsFour;
  }
}NET_BIT_FLAGS, *LPNET_BIT_FLAGS;
#pragma pack(pop)
////////////////////////////

enum enFILTERS_FLAGS
{
  enFILTERS_FOLDERS = 0x01,
  enFILTERS_HIDDEN = 0x02,
  enFILTERS_SYSTEM = 0x04,
  enFILTERS_SYMLINK = 0x08,
};
