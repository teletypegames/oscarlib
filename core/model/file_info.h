/* What the Ultimate says about one file: size, FAT date and time, the type as
 * extension (three characters, space padded), the attributes (ENTRY_*). */
#ifndef OSCARLIB_FILE_INFO_H
#define OSCARLIB_FILE_INFO_H

#include "common.h"

typedef struct {
  u32 size;
  u16 date;
  u16 time;
  char extension[4];
  u8 attrib;
} FileInfo;

#endif
