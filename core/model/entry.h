/* One entry of a listing: a file or folder of the Ultimate (FAT attributes),
 * or a file of a disk drive (its CBM type in the top two bits, its size in
 * blocks). */
#ifndef OSCARLIB_ENTRY_H
#define OSCARLIB_ENTRY_H

#include "common.h"

/* The longest path and name (with the end); a project's common.h may set them. */
#ifndef PATH_MAX_LEN
#define PATH_MAX_LEN 160
#endif
#ifndef NAME_MAX_LEN
#define NAME_MAX_LEN 64
#endif

#define ENTRY_READONLY 0x01
#define ENTRY_HIDDEN 0x02
#define ENTRY_SYSTEM 0x04
#define ENTRY_VOLUME 0x08
#define ENTRY_DIR 0x10
#define ENTRY_ARCHIVE 0x20

/* The most entries a listing holds. */
#define LISTING_MAX 400

#define CBM_TYPE_PRG 0
#define CBM_TYPE_SEQ 1
#define CBM_TYPE_USR 2
#define CBM_TYPE_REL 3
/* A folder of a drive (DIR on an SD2IEC or a CMD drive, CBM: a partition),
 * kept as ENTRY_DIR. */
#define CBM_TYPE_DIR 4

typedef struct {
  u8 attrib;
  u16 blocks;
  char name[NAME_MAX_LEN];
} Entry;

u8 entry_is_dir( const Entry *entry );
u8 entry_is_parent( const Entry *entry );
/* The CBM type (CBM_*) of a drive's file. */
u8 entry_type( const Entry *entry );
/* The attribute byte of a drive's file of +type+ (ENTRY_DIR for
 * CBM_TYPE_DIR). */
u8 entry_file_attrib( u8 type );

#endif
