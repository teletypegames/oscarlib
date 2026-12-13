#include <string.h>
#include "platform/iec.h"
#include "platform/iec_status.h"
#include "model/cbm_name.h"
#include "model/cbm_dir.h"
#include "model/entry.h"

/* Logical files: the directory, the reader, the writer, and the command
 * channel of each drive. The command channel stays open while the program
 * runs: closing it would close every file of that drive. */
#define LFN_DIR 4
#define LFN_READER 2
#define LFN_WRITER 3
#define LFN_COMMAND 12

static u8 command_open[IEC_LAST + 1];
static char text[48];

/* The KERNAL's file calls, as cc65's cbm_open, cbm_read and cbm_write
 * behaved: a read goes on until +length+ bytes or a status, and keeps the
 * last byte when the status is only the end (EOI, $40); a file can be read
 * again later (the status channel of a drive is). */
#define ST_EOI 0x40

// clang-format off
static u8 k_setnam_open( u8 lfn, u8 device, u8 secondary, const char *name, u8 length ) {
  return __asm {
        lda length
        ldx name
        ldy name + 1
        jsr $ffbd
        lda lfn
        ldx device
        ldy secondary
        jsr $ffba
        jsr $ffc0
        lda #0
        rol
        sta accu
        lda #0
        sta accu + 1
  };
}

static void k_close( u8 lfn ) {
  __asm {
        lda lfn
        jsr $ffc3
  }
}

static u8 k_chkin( u8 lfn ) {
  return __asm {
        ldx lfn
        jsr $ffc6
        lda #0
        rol
        sta accu
        lda #0
        sta accu + 1
  };
}

static u8 k_chkout( u8 lfn ) {
  return __asm {
        ldx lfn
        jsr $ffc9
        lda #0
        rol
        sta accu
        lda #0
        sta accu + 1
  };
}

static u8 k_chrin( void ) {
  return __asm {
        jsr $ffcf
        sta accu
        lda #0
        sta accu + 1
  };
}

static void k_chrout( u8 c ) {
  __asm {
        lda c
        jsr $ffd2
  }
}

static void k_clrchn( void ) {
  __asm {
        jsr $ffcc
  }
}

static u8 status( void ) {
  return __asm {
        jsr $ffb7
        sta accu
        lda #0
        sta accu + 1
  };
}

static void listen_probe( u8 device ) {
  __asm {
        lda device
        jsr $ffb1
        lda #$6f
        jsr $ff93
        jsr $ffae
  }
}
// clang-format on

/* 0 when it opened (the carry of OPEN clear). */
static u8 open_file( u8 lfn, u8 device, u8 secondary, const char *name ) {
  return k_setnam_open( lfn, device, secondary, name, (u8)strlen( name ) );
}

static int read_file( u8 lfn, void *buffer, u16 length ) {
  u8 *to = (u8 *)buffer;
  u16 n = 0;
  u8 c, st;
  if ( k_chkin( lfn ) ) return -1;
  while ( n < length ) {
    c = k_chrin();
    st = status();
    if ( st & ~ST_EOI ) break;
    to[n++] = c;
    if ( st ) break;
  }
  k_clrchn();
  return (int)n;
}

static int write_file( u8 lfn, const void *data, u16 length ) {
  const u8 *from = (const u8 *)data;
  u16 n;
  if ( k_chkout( lfn ) ) return -1;
  for ( n = 0; n < length; ++n ) k_chrout( from[n] );
  k_clrchn();
  return (int)length;
}

u8 command_channel( u8 device ) {
  if ( command_open[device] ) return 1;
  if ( open_file( (u8)( LFN_COMMAND + device ), device, 15, "" ) ) {
    k_close( (u8)( LFN_COMMAND + device ) );
    return 0;
  }
  command_open[device] = 1;
  return 1;
}

static void forget( u8 device ) {
  k_close( (u8)( LFN_COMMAND + device ) );
  command_open[device] = 0;
}

void iec_read_status( u8 device ) {
  int n;
  char *end;
  if ( !command_channel( device ) ) {
    iec_set_status( "99,DEVICE NOT PRESENT" );
    return;
  }
  n = read_file( (u8)( LFN_COMMAND + device ), text, sizeof( text ) - 1 );
  if ( n <= 0 || ( status() & 0x80 ) ) {
    forget( device );
    iec_set_status( "99,DEVICE NOT PRESENT" );
    return;
  }
  text[n] = 0;
  end = strchr( text, 13 );
  if ( end ) *end = 0;
  pet_name_to_ascii( text, text );
  iec_set_status( text );
}

/* LISTEN and a secondary address: a device that is not there leaves bit 7
 * of the KERNAL status ($90) set. Reading the status channel of a missing
 * device instead does not come back. */
u8 iec_present( u8 device ) {
  *(volatile u8 *)0x90 = 0;
  listen_probe( device );
  if ( status() & 0x80 ) {
    command_open[device] = 0;
    iec_set_status( "99,DEVICE NOT PRESENT" );
    return 0;
  }
  iec_read_status( device );
  return iec_status_code() != 99;
}

/* The next byte of the directory (its channel is the input), or -1 at its
 * end or on a failure. */
static u8 dir_ended;

static int dir_byte( void ) {
  u8 c, st;
  if ( dir_ended ) return -1;
  c = k_chrin();
  st = status();
  if ( st & ~ST_EOI ) {
    dir_ended = 1;
    return -1;
  }
  if ( st ) dir_ended = 1;
  return c;
}

u8 iec_list( u8 device, char *title, char *id, u16 *free_blocks, IecEntryFn each, void *context ) {
  static u8 line[48];
  static DirLine entry;
  static char name[17];
  int b, lo, hi;
  u8 n;
  u16 number;
  title[0] = 0;
  id[0] = 0;
  *free_blocks = 0;
  if ( !iec_present( device ) ) return 0;
  if ( open_file( LFN_DIR, device, 0, "$" ) || k_chkin( LFN_DIR ) ) {
    k_close( LFN_DIR );
    iec_read_status( device );
    return 0;
  }
  dir_ended = 0;
  dir_byte();
  dir_byte();
  for ( ;; ) {
    lo = dir_byte();
    hi = dir_byte();
    if ( lo < 0 || hi < 0 || !( lo | hi ) ) break;
    lo = dir_byte();
    hi = dir_byte();
    if ( lo < 0 || hi < 0 ) break;
    number = (u16)( lo | ( hi << 8 ) );
    n = 0;
    while ( ( b = dir_byte() ) > 0 ) {
      if ( n < sizeof( line ) - 1 ) line[n++] = (u8)b;
    }
    line[n] = 0;
    if ( b < 0 ) break;
    cbm_dir_line( number, line, &entry );
    if ( entry.kind == DIR_FREE ) {
      *free_blocks = entry.blocks;
      break;
    }
    pet_name_to_ascii( entry.name, name );
    if ( entry.kind == DIR_HEADER ) {
      strcpy( title, name );
      pet_name_to_ascii( entry.id, id );
      if ( !each ) break;
      continue;
    }
    if ( entry.kind != DIR_FILE || !each ) continue;
    if ( !each( name, entry.type, entry.blocks, context ) ) break;
  }
  k_clrchn();
  k_close( LFN_DIR );
  iec_read_status( device );
  return 1;
}

static const char type_letters[4] = { 'P', 'S', 'U', 'L' };

u8 iec_open( u8 handle, u8 device, const char *name, u8 type ) {
  u8 lfn = LFN_READER;
  u8 mode = 'R';
  u8 n;
  if ( handle == IEC_WRITER ) {
    lfn = LFN_WRITER;
    mode = 'W';
  }
  if ( !command_channel( device ) ) {
    iec_set_status( "99,DEVICE NOT PRESENT" );
    return 0;
  }
  ascii_name_to_pet( name, text );
  n = (u8)strlen( text );
  text[n++] = ',';
  text[n++] = type_letters[type & 3];
  text[n++] = ',';
  text[n++] = (char)mode;
  text[n] = 0;
  if ( open_file( lfn, device, lfn, text ) ) {
    k_close( lfn );
    iec_read_status( device );
    return 0;
  }
  iec_read_status( device );
  if ( iec_status_code() >= 20 ) {
    k_close( lfn );
    return 0;
  }
  return 1;
}

u16 iec_read( u8 *buffer, u16 length ) {
  int n = read_file( LFN_READER, buffer, length );
  if ( n <= 0 ) return 0;
  return (u16)n;
}

u8 iec_write( const u8 *data, u16 length ) {
  return write_file( LFN_WRITER, data, length ) == (int)length;
}

void iec_close( u8 handle ) {
  if ( handle == IEC_WRITER ) k_close( LFN_WRITER );
  else k_close( LFN_READER );
}

u8 iec_command( u8 device, const char *command ) {
  if ( !command_channel( device ) ) {
    iec_set_status( "99,DEVICE NOT PRESENT" );
    return 0;
  }
  ascii_name_to_pet( command, text );
  write_file( (u8)( LFN_COMMAND + device ), text, (u16)strlen( text ) );
  iec_read_status( device );
  return iec_status_code() < 20;
}
