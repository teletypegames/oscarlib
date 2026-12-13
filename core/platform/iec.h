/* Disk drives on the IEC bus, through the KERNAL: the Ultimate's own drives
 * (A and B, usually 8 and 9) and real drives plugged in (10, 11). The UCI
 * DOS target cannot reach them, so a drive is worked file by file:
 * the directory with "$", files through channels 2 and 3, commands through
 * channel 15. Names here are ASCII (model/cbm_name.h converts both ways);
 * a type is a CBM_* of model/entry.h. */
#ifndef OSCARLIB_IEC_H
#define OSCARLIB_IEC_H

#include "common.h"

#define IEC_FIRST 8
#define IEC_LAST 11

#define IEC_READER 0
#define IEC_WRITER 1

/* For every file: its name (ASCII), type (CBM_*) and size in blocks;
 * returns 0 to stop. */
typedef u8 ( *IecEntryFn )( const char *name, u8 type, u16 blocks, void *context );

/* 1 when a device answers at +device+. */
u8 iec_present( u8 device );
/* Reads the directory: the disk name into +title+ (17 bytes), its ID and
 * DOS type into +id+ (6 bytes, "ID 2A"), the free blocks into
 * +free_blocks+, every file (and folder: CBM_TYPE_DIR) through +each+; with
 * +each+ 0 only the header line. */
u8 iec_list( u8 device, char *title, char *id, u16 *free_blocks, IecEntryFn each, void *context );
/* Opens a file on +handle+ (IEC_READER or IEC_WRITER); 0 and the drive's
 * status in iec_status when it cannot. */
u8 iec_open( u8 handle, u8 device, const char *name, u8 type );
/* Reads up to +length+ bytes; 0 at the end. */
u16 iec_read( u8 *buffer, u16 length );
u8 iec_write( const u8 *data, u16 length );
void iec_close( u8 handle );
/* Sends a DOS command ("S0:NAME", "R0:NEW=OLD", "CD:FOLDER", "N0:NAME,ID")
 * and reads the status; 1 when it is below 20. */
u8 iec_command( u8 device, const char *command );
/* Reads the drive's status channel. */
void iec_read_status( u8 device );

/* "62,FILE NOT FOUND,00,00": the drive's last status, ASCII. */
const char *iec_status( void );
/* Its number (0 OK, 1 files scratched, 62 not found, 63 exists...), 99 when
 * the drive did not answer. */
u8 iec_status_code( void );
/* Its text without the numbers ("FILE NOT FOUND"). */
const char *iec_status_text( void );

#endif
