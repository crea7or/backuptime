// Document modified at : Sunday, October 16, 2016 2:16:40 AM , by user : Pavel , from computer : CREA7OR
#pragma once

#pragma pack(push, 1)

typedef struct BitFlags {
  BitFlags() {
    un_bit_flags.bit_flags = 0;
  }

  union {
    struct {
      BYTE flags_one;
      BYTE flags_two;
      BYTE flags_three;
      BYTE flags_four;
    } un_bit_byte_flags;

    DWORD bit_flags;
  } un_bit_flags;

  // Implementation

  // Flags
  DWORD GetFlags() {
    return un_bit_flags.bit_flags;
  }

  void SetFlags(DWORD flags) {
    un_bit_flags.bit_flags = flags;
  }

  BOOL GetFlag(DWORD flag) {
    if ((un_bit_flags.bit_flags & flag) > 0) {
      return TRUE;
    } else {
      return FALSE;
    }
  }

  void SetFlag(DWORD flag, BOOL set) {
    if (set) {
      un_bit_flags.bit_flags |= flag;
    } else {
      un_bit_flags.bit_flags &= ~flag;
    }
  }

  BYTE GetByteFlags() {
    return un_bit_flags.un_bit_byte_flags.flags_one;
  }

  void SetByteFlags(BYTE flag) {
    un_bit_flags.un_bit_byte_flags.flags_one = flag;
  }

  BOOL GetByteFlag(BYTE flag) {
    if ((un_bit_flags.un_bit_byte_flags.flags_one & flag) > 0) {
      return TRUE;
    } else {
      return FALSE;
    }
  }

  void SetByteFlag(BYTE flag, BOOL set) {
    if (set) {
      un_bit_flags.un_bit_byte_flags.flags_one |= flag;
    } else {
      un_bit_flags.un_bit_byte_flags.flags_one &= ~flag;
    }
  }

  BYTE GetByteFlagOne() {
    return un_bit_flags.un_bit_byte_flags.flags_one;
  }

  BYTE GetByteFlagTwo() {
    return un_bit_flags.un_bit_byte_flags.flags_two;
  }

  BYTE GetByteFlagThree() {
    return un_bit_flags.un_bit_byte_flags.flags_three;
  }

  BYTE GetByteFlagFour() {
    return un_bit_flags.un_bit_byte_flags.flags_four;
  }

  void SetByteFlagOne(BYTE flags_one) {
    un_bit_flags.un_bit_byte_flags.flags_one = flags_one;
  }

  void SetByteFlagTwo(BYTE flags_two) {
    un_bit_flags.un_bit_byte_flags.flags_two = flags_two;
  }

  void SetByteFlagThree(BYTE flags_three) {
    un_bit_flags.un_bit_byte_flags.flags_three = flags_three;
  }

  void SetByteFlagFour(BYTE flags_four) {
    un_bit_flags.un_bit_byte_flags.flags_four = flags_four;
  }

} BitFlags, *BitFlagsPointer;

#pragma pack(pop)

////////////////////////////

enum FilterFlag {
  enFILTERS_FOLDERS = 0x01,
  enFILTERS_HIDDEN = 0x02,
  enFILTERS_SYSTEM = 0x04,
  enFILTERS_SYMLINK = 0x08,
};
