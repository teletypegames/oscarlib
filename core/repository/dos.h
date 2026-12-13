/* The Ultimate DOS target. Two instances, $01 and $02, each with its own
 * current directory, directory list and one open file: one caller (the left panel of a file manager)
 * talks to $01, the other to $02.
 *
 * Source: software/filemanager/dos.h and dos.cc of GideonZ/1541ultimate and
 * the "Ultimate DOS" 1.2 document. Paths come back with a trailing slash
 * ("/SD/Games/"), the root is "/". A failed call leaves the Ultimate's
 * words in dos_error(). Attributes are the ENTRY_* bits. */
#ifndef OSCARLIB_DOS_H
#define OSCARLIB_DOS_H

#include "common.h"

/* The longest path and name (with the end); a project's common.h may set them. */
#ifndef PATH_MAX_LEN
#define PATH_MAX_LEN 160
#endif
#ifndef NAME_MAX_LEN
#define NAME_MAX_LEN 64
#endif
#include "model/entry.h"
#include "model/file_info.h"

#define DOS_LEFT 1
#define DOS_RIGHT 2

#define DOS_READ 0x01
#define DOS_WRITE 0x02
#define DOS_CREATE_NEW 0x04
#define DOS_CREATE_ALWAYS 0x08

/* Called for every directory entry; returns 0 to stop the listing. */
typedef u8 ( *DosEntryFn )( u8 attrib, const char *name, void *context );

u8 dos_identify( u8 target );
u8 dos_cd( u8 target, const char *path );
u8 dos_home( u8 target );
/* Copies the current path into +path+ (PATH_MAX_LEN). */
u8 dos_get_path( u8 target, char *path );
/* Lists the current directory, sorted the Ultimate's way (directories first). */
u8 dos_list( u8 target, DosEntryFn each, void *context );
u8 dos_stat( u8 target, const char *name, FileInfo *info );
u8 dos_mkdir( u8 target, const char *name );
u8 dos_delete( u8 target, const char *name );
u8 dos_rename( u8 target, const char *from, const char *to );
/* Copies +name+ (file or whole directory) into the absolute directory
 * +destination+, in the Ultimate; never overwrites. Blocks until done. */
u8 dos_copy( u8 target, const char *name, const char *destination );
u8 dos_open( u8 target, const char *name, u8 mode );
u8 dos_close( u8 target );
u8 dos_seek( u8 target, u32 position );
/* Reads up to +length+ bytes into +buffer+; returns the count. */
u16 dos_read( u8 target, u8 *buffer, u16 length );
u8 dos_write( u8 target, const u8 *data, u16 length );
/* Mounts the disk image +name+ on the drive at IEC address +drive+. */
u8 dos_mount( u8 target, u8 drive, const char *name );
u8 dos_unmount( u8 target, u8 drive );
/* The Ultimate's clock as "14:02" into +out+ (6 bytes). */
u8 dos_clock( u8 target, char *out );
/* The last status without its number ("FILE NOT FOUND"). */
const char *dos_error( void );
/* 1 when the last failure was a file that exists already. */
u8 dos_exists_error( void );

#endif
