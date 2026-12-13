/* Every C64 module of oscarlib in one Oscar64 program: it only has to build
 * (make build-c64), so each module is called once. */
#include "error.h"
#include "model/cbm_dir.h"
#include "model/cbm_name.h"
#include "platform/clock.h"
#include "platform/iec.h"
#include "platform/iec_status.h"
#include "platform/uci.h"
#include "repository/dos.h"

static u8 each( const char *name, u8 type, u16 blocks, void *context ) {
  (void)name;
  (void)type;
  (void)blocks;
  (void)context;
  return 1;
}

int main( void ) {
  static char title[17], id[6], path[PATH_MAX_LEN];
  static DirLine line;
  u16 free_blocks;
  error_clear();
  if ( uci_present() && dos_get_path( 1, path ) ) error_set( path );
  iec_list( 8, title, id, &free_blocks, each, 0 );
  cbm_dir_line( 0, (const u8 *)"\"A\" PRG", &line );
  return (int)( clock_ticks() + iec_status_code() );
}
