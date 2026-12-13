#include <string.h>
#include "repository/dos.h"
#include "platform/uci.h"

#define CMD_IDENTIFY 0x01
#define CMD_OPEN_FILE 0x02
#define CMD_CLOSE_FILE 0x03
#define CMD_READ_DATA 0x04
#define CMD_WRITE_DATA 0x05
#define CMD_FILE_SEEK 0x06
#define CMD_FILE_STAT 0x08
#define CMD_DELETE_FILE 0x09
#define CMD_RENAME_FILE 0x0A
#define CMD_COPY_FILE 0x0B
#define CMD_CHANGE_DIR 0x11
#define CMD_GET_PATH 0x12
#define CMD_OPEN_DIR 0x13
#define CMD_READ_DIR 0x14
#define CMD_CREATE_DIR 0x16
#define CMD_COPY_HOME_PATH 0x17
#define CMD_MOUNT_DISK 0x23
#define CMD_UMOUNT_DISK 0x24
#define CMD_GET_TIME 0x26

#define WRITE_CHUNK 512

static u8 request[4 + PATH_MAX_LEN + NAME_MAX_LEN + 2];
static u16 request_length;

static void begin( u8 target, u8 command ) {
  request[0] = target;
  request[1] = command;
  request_length = 2;
}

static void add_byte( u8 b ) {
  request[request_length++] = b;
}

static void add_text( const char *text ) {
  u16 n = (u16)strlen( text );
  if ( request_length + n > sizeof( request ) - 1 ) n = (u16)( sizeof( request ) - 1 - request_length );
  memcpy( request + request_length, text, n );
  request_length += n;
}

static u8 call( u32 patience ) {
  return uci_call( request, request_length, patience );
}

u8 dos_identify( u8 target ) {
  begin( target, CMD_IDENTIFY );
  return call( UCI_QUICK ) && uci_reply_length() > 0;
}

u8 dos_cd( u8 target, const char *path ) {
  begin( target, CMD_CHANGE_DIR );
  add_text( path );
  return call( UCI_LONG );
}

u8 dos_home( u8 target ) {
  /* An empty home folder leaves the target where it was: start from the
     * root so that "no home" means the root (measured on a C64 Ultimate). */
  if ( !dos_cd( target, "/" ) ) return 0;
  begin( target, CMD_COPY_HOME_PATH );
  return call( UCI_LONG );
}

u8 dos_get_path( u8 target, char *path ) {
  u16 n;
  begin( target, CMD_GET_PATH );
  if ( !call( UCI_QUICK ) ) return 0;
  n = uci_reply_length();
  if ( n > PATH_MAX_LEN - 1 ) n = PATH_MAX_LEN - 1;
  memcpy( path, uci_reply(), n );
  path[n] = 0;
  return 1;
}

u8 dos_list( u8 target, DosEntryFn each, void *context ) {
  u8 state;
  begin( target, CMD_OPEN_DIR );
  if ( !call( UCI_LONG ) ) return 0;
  if ( uci_status()[1] == '1' ) return 1;
  begin( target, CMD_READ_DIR );
  state = uci_send( request, request_length, UCI_LONG );
  while ( state == UCI_LAST || state == UCI_MORE ) {
    uci_read_packet();
    if ( uci_reply_length() > 1 ) {
      u16 n = uci_reply_length() - 1;
      if ( n > NAME_MAX_LEN - 1 ) n = NAME_MAX_LEN - 1;
      uci_reply()[1 + n] = 0;
      if ( !each( uci_reply()[0], (const char *)uci_reply() + 1, context ) ) {
        if ( state == UCI_MORE ) uci_abort();
        else uci_accept( state, UCI_QUICK );
        return 1;
      }
    }
    state = uci_accept( state, UCI_LONG );
  }
  return 1;
}

static u32 le32( const u8 *p ) {
  return (u32)p[0] | ( (u32)p[1] << 8 ) | ( (u32)p[2] << 16 ) | ( (u32)p[3] << 24 );
}

u8 dos_stat( u8 target, const char *name, FileInfo *info ) {
  begin( target, CMD_FILE_STAT );
  add_text( name );
  /* FILE_STAT is the one command the firmware does not end with a zero
     * itself (dos.cc): without it the name runs into the old buffer. */
  add_byte( 0 );
  if ( !call( UCI_LONG ) || uci_reply_length() < 12 ) return 0;
  info->size = le32( uci_reply() );
  info->date = (u16)( uci_reply()[4] | ( uci_reply()[5] << 8 ) );
  info->time = (u16)( uci_reply()[6] | ( uci_reply()[7] << 8 ) );
  memcpy( info->extension, uci_reply() + 8, 3 );
  info->extension[3] = 0;
  info->attrib = uci_reply()[11];
  return 1;
}

u8 dos_mkdir( u8 target, const char *name ) {
  begin( target, CMD_CREATE_DIR );
  add_text( name );
  return call( UCI_LONG );
}

u8 dos_delete( u8 target, const char *name ) {
  begin( target, CMD_DELETE_FILE );
  add_text( name );
  return call( UCI_LONG );
}

u8 dos_rename( u8 target, const char *from, const char *to ) {
  begin( target, CMD_RENAME_FILE );
  add_text( from );
  add_byte( 0 );
  add_text( to );
  return call( UCI_LONG );
}

u8 dos_copy( u8 target, const char *name, const char *destination ) {
  begin( target, CMD_COPY_FILE );
  add_text( name );
  add_byte( 0 );
  add_text( destination );
  return call( UCI_FOREVER );
}

u8 dos_open( u8 target, const char *name, u8 mode ) {
  begin( target, CMD_OPEN_FILE );
  add_byte( mode );
  add_text( name );
  return call( UCI_LONG );
}

u8 dos_close( u8 target ) {
  begin( target, CMD_CLOSE_FILE );
  return call( UCI_LONG );
}

u8 dos_seek( u8 target, u32 position ) {
  begin( target, CMD_FILE_SEEK );
  add_byte( (u8)position );
  add_byte( (u8)( position >> 8 ) );
  add_byte( (u8)( position >> 16 ) );
  add_byte( (u8)( position >> 24 ) );
  return call( UCI_LONG );
}

u16 dos_read( u8 target, u8 *buffer, u16 length ) {
  u16 got = 0, n;
  u8 state;
  begin( target, CMD_READ_DATA );
  add_byte( (u8)length );
  add_byte( (u8)( length >> 8 ) );
  state = uci_send( request, request_length, UCI_LONG );
  while ( state == UCI_LAST || state == UCI_MORE ) {
    uci_read_packet();
    n = uci_reply_length();
    if ( got + n > length ) n = length - got;
    memcpy( buffer + got, uci_reply(), n );
    got += n;
    state = uci_accept( state, UCI_LONG );
  }
  return got;
}

u8 dos_write( u8 target, const u8 *data, u16 length ) {
  static u8 chunk[4 + WRITE_CHUNK];
  u16 part;
  chunk[0] = target;
  chunk[1] = CMD_WRITE_DATA;
  chunk[2] = 0;
  chunk[3] = 0;
  while ( length ) {
    part = length;
    if ( part > WRITE_CHUNK ) part = WRITE_CHUNK;
    memcpy( chunk + 4, data, part );
    if ( !uci_call( chunk, 4 + part, UCI_LONG ) ) return 0;
    data += part;
    length -= part;
  }
  return 1;
}

u8 dos_mount( u8 target, u8 drive, const char *name ) {
  begin( target, CMD_MOUNT_DISK );
  add_byte( drive );
  add_text( name );
  return call( UCI_LONG );
}

const char *dos_error( void ) {
  return uci_status_text();
}

u8 dos_exists_error( void ) {
  return !strcmp( uci_status_text(), "FILE EXISTS" );
}

u8 dos_clock( u8 target, char *out ) {
  out[0] = 0;
  begin( target, CMD_GET_TIME );
  /* "2026/11/22 14:02:33" */
  if ( !call( UCI_QUICK ) || uci_reply_length() < 16 ) return 0;
  memcpy( out, uci_reply() + 11, 5 );
  out[5] = 0;
  return 1;
}

u8 dos_unmount( u8 target, u8 drive ) {
  begin( target, CMD_UMOUNT_DISK );
  add_byte( drive );
  return call( UCI_LONG );
}
