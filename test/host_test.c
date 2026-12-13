/* oscarlib's self-test, on the host (cc) and on Oscar64's 6502 emulator
 * (-dSIM_TEST): the CBM names and directory lines, the error, the Command
 * Interface (platform/uci.c, repository/uci/dos.c) on the register model
 * platform/host/uci_sim.c with a scripted DOS target; on the host also the
 * drives on folders (platform/host/iec.c). */
#include <string.h>
#include "error.h"
#include "model/cbm_dir.h"
#include "model/cbm_name.h"
#include "model/entry.h"
#include "platform/iec.h"
#include "platform/iec_status.h"
#include "platform/uci.h"
#include "platform/host/uci_sim.h"
#include "repository/dos.h"
#ifndef SIM_TEST
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include "platform/host/iec_model.h"
#endif

static u16 checks, failures;

#ifdef SIM_TEST
#include <stdio.h>
#endif

#define CHECK( cond )                                                                                                  \
  do {                                                                                                                 \
    ++checks;                                                                                                          \
    if ( !( cond ) ) {                                                                                                 \
      ++failures;                                                                                                      \
      printf( "%s:%d: FAILED: %s\n", __FILE__, __LINE__, #cond );                                                      \
    }                                                                                                                  \
  } while ( 0 )

static void test_error( void ) {
  error_clear();
  CHECK( !error_any() && !strcmp( error_text(), "" ) );
  error_set( "DISK FULL" );
  CHECK( error_any() && !strcmp( error_text(), "DISK FULL" ) );
  error_set( "0123456789012345678901234567890123456789012345678901234567890123456789" );
  CHECK( strlen( error_text() ) == 47 );
}

static void test_names( void ) {
  char cbm[20], back[20];
  u8 type;
  cbm_name_for( "My Game.prg", cbm, &type );
  CHECK( !strcmp( cbm, "MY GAME" ) && type == CBM_TYPE_PRG );
  cbm_name_for( "readme.seq", cbm, &type );
  CHECK( !strcmp( cbm, "README" ) && type == CBM_TYPE_SEQ );
  cbm_name_for( "a,b:c*d.txt", cbm, &type );
  CHECK( !strcmp( cbm, "A-B-C-D" ) && type == CBM_TYPE_PRG );
  cbm_name_for( "a very long file name here.d64", cbm, &type );
  CHECK( strlen( cbm ) == 16 );
  ascii_name_to_pet( "Abc", cbm );
  CHECK( (u8)cbm[0] == 0x41 && (u8)cbm[1] == 0xC2 );
  pet_name_to_ascii( cbm, back );
  CHECK( !strcmp( back, "Abc" ) );
  CHECK( !strcmp( cbm_type_name( CBM_TYPE_SEQ ), "SEQ" ) );
  iec_set_status( "62,FILE NOT FOUND,00,00" );
  CHECK( iec_status_code() == 62 );
}

static void test_dir_lines( void ) {
  static DirLine line;
  CHECK( cbm_dir_line( 0, (const u8 *)"\x12\"MY DISK         \" 2A 2A", &line ) == DIR_HEADER );
  CHECK( !strcmp( line.name, "MY DISK         " ) && !strcmp( line.id, "2A 2A" ) );
  CHECK( cbm_dir_line( 33, (const u8 *)"   \"GAME\"            PRG", &line ) == DIR_FILE );
  CHECK( line.blocks == 33 && line.type == CBM_TYPE_PRG );
  CHECK( cbm_dir_line( 1, (const u8 *)" \"NOTES\"  *SEQ<", &line ) == DIR_FILE && line.type == CBM_TYPE_SEQ );
  CHECK( cbm_dir_line( 0, (const u8 *)"   \"GAMES\"            DIR", &line ) == DIR_FILE );
  CHECK( line.type == CBM_TYPE_DIR && entry_file_attrib( line.type ) == ENTRY_DIR );
  CHECK( cbm_dir_line( 0, (const u8 *)" \"GONE\" DEL", &line ) == DIR_OTHER );
  CHECK( cbm_dir_line( 664, (const u8 *)"BLOCKS FREE.", &line ) == DIR_FREE && line.blocks == 664 );
}

/* A DOS target ($01) with one folder: CHANGE_DIR to "/GAMES/" works, any
 * other fails; GET_PATH answers the path; READ_DIR lists two entries, one a
 * packet. */
static char path[32];
static u8 listed;

static u8 dos_target( const u8 *command, u16 length ) {
  (void)length;
  switch ( command[1] ) {
    case 0x11:
      if ( !strcmp( (const char *)command + 2, "/GAMES/" ) ) {
        strcpy( path, "/GAMES/" );
        uci_sim_status( "00,OK" );
      }
      else {
        uci_sim_status( "83,PATH NOT FOUND" );
      }
      return 1;
    case 0x12:
      uci_sim_data( path, (u16)strlen( path ) );
      uci_sim_status( "00,OK" );
      return 1;
    case 0x13: uci_sim_status( "00,OK" ); return 1;
    case 0x14:
      listed = 0;
      uci_sim_data( "\x10MUSIC", 6 );
      uci_sim_status( "" );
      return 0;
  }
  uci_sim_status( "99,FUNCTION NOT IMPLEMENTED" );
  return 1;
}

static u8 dos_next( void ) {
  uci_sim_data( "\x20GAME.PRG", 9 );
  uci_sim_status( "00,OK" );
  listed = 1;
  return 1;
}

static const UciSimTarget dos = { dos_target, dos_next, 0 };

static u8 seen;
static char names[2][16];

static u8 each( u8 attrib, const char *name, void *context ) {
  (void)context;
  if ( seen < 2 ) {
    strcpy( names[seen], name );
    if ( attrib & ENTRY_DIR ) strcat( names[seen], "/" );
  }
  ++seen;
  return 1;
}

static void test_uci( void ) {
  static char got[PATH_MAX_LEN];
  uci_sim_start();
  uci_sim_enable( 0 );
  CHECK( !uci_present() );
  uci_sim_enable( 1 );
  CHECK( uci_present() );
  CHECK( !dos_cd( 1, "/GAMES/" ) && !strcmp( dos_error(), "UNKNOWN TARGET" ) );
  uci_sim_target( 1, &dos );
  strcpy( path, "/" );
  CHECK( !dos_cd( 1, "/NOPE/" ) && !strcmp( dos_error(), "PATH NOT FOUND" ) );
  CHECK( dos_cd( 1, "/GAMES/" ) && dos_get_path( 1, got ) && !strcmp( got, "/GAMES/" ) );
  CHECK( dos_list( 1, each, 0 ) && seen == 2 && listed );
  CHECK( !strcmp( names[0], "MUSIC/" ) && !strcmp( names[1], "GAME.PRG" ) );
  CHECK( uci_sim_state() == UCI_IDLE );
  uci_sim_leave_more();
  CHECK( uci_sim_state() == UCI_MORE );
  uci_reset();
  CHECK( uci_sim_state() == UCI_IDLE );
}

#ifndef SIM_TEST
static char drive_title[17], drive_id[6];
static u8 drive_files;

static u8 each_drive( const char *name, u8 type, u16 blocks, void *context ) {
  (void)blocks;
  (void)context;
  if ( !strcmp( name, "HELLO" ) && type == CBM_TYPE_PRG ) ++drive_files;
  if ( !strcmp( name, "GAMES" ) && type == CBM_TYPE_DIR ) ++drive_files;
  return 1;
}

static void test_drives( const char *root ) {
  char dir[512];
  FILE *f;
  u16 free_blocks;
  snprintf( dir, sizeof( dir ), "%s/IEC8", root );
  mkdir( dir, 0755 );
  snprintf( dir, sizeof( dir ), "%s/IEC8/GAMES", root );
  mkdir( dir, 0755 );
  snprintf( dir, sizeof( dir ), "%s/IEC8/HELLO.PRG", root );
  f = fopen( dir, "wb" );
  fwrite( "\x01\x08hi", 1, 4, f );
  fclose( f );
  iec_model_start( root );
  CHECK( !iec_present( 9 ) && iec_present( 8 ) );
  CHECK( iec_list( 8, drive_title, drive_id, &free_blocks, each_drive, 0 ) && drive_files == 2 );
  CHECK( !strcmp( drive_id, "ID 2A" ) );
  CHECK( iec_command( 8, "CD:GAMES" ) && strstr( iec_model_commands(), "CD:GAMES\n" ) );
}
#endif

int main( void ) {
  test_error();
  test_names();
  test_dir_lines();
  test_uci();
#ifndef SIM_TEST
  {
    const char *root = getenv( "TEST_ROOT" );
    if ( root ) test_drives( root );
  }
#endif
  printf( "%u checks, %u failed\n", (unsigned)checks, (unsigned)failures );
  return failures != 0;
}
