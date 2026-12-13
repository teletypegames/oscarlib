/* A host model of the IEC drives for the tests (src/iec.h): device N is the
 * folder IEC<N> under the model root, a file "NAME" of type PRG is the host
 * file "NAME.PRG", a host folder a DIR entry (as on an SD2IEC: CD:NAME,
 * CD:<left arrow>, CD//). Status texts as a CBM drive sends them. */
#define _DEFAULT_SOURCE
#include <ctype.h>
#include <dirent.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>
#include "platform/iec.h"
#include "platform/iec_status.h"
#include "platform/host/iec_model.h"
#include "model/entry.h"

static char root[1024];
static char cwd[IEC_LAST + 1][512];
static char commands[512];
static FILE *files[2];
static const char *const extensions[4] = { "PRG", "SEQ", "USR", "REL" };

void iec_model_start( const char *folder ) {
  int i;
  snprintf( root, sizeof( root ), "%s", folder );
  for ( i = 0; i <= IEC_LAST; ++i ) cwd[i][0] = 0;
  commands[0] = 0;
}

const char *iec_model_commands( void ) {
  return commands;
}

static void set( const char *text ) {
  iec_set_status( text );
}

static void device_root( u8 device, char *out, size_t size ) {
  snprintf( out, size, "%s/IEC%u", root, device );
}

static void device_dir( u8 device, char *out, size_t size ) {
  snprintf( out, size, "%s/IEC%u%s", root, device, cwd[device] );
}

u8 iec_present( u8 device ) {
  char dir[1100];
  struct stat st;
  device_root( device, dir, sizeof( dir ) );
  if ( stat( dir, &st ) || !S_ISDIR( st.st_mode ) ) {
    set( "99,DEVICE NOT PRESENT" );
    return 0;
  }
  set( "00, OK,00,00" );
  return 1;
}

void iec_read_status( u8 device ) {
  (void)device;
}

static int type_of( const char *ext ) {
  int i;
  for ( i = 0; i < 4; ++i )
    if ( !strcasecmp( ext, extensions[i] ) ) return i;
  return -1;
}

static int compare( const void *a, const void *b ) {
  return strcmp( *(char *const *)a, *(char *const *)b );
}

u8 iec_list( u8 device, char *title, char *id, u16 *free_blocks, IecEntryFn each, void *context ) {
  char dir[1100], path[2200], name[64];
  char *names[300];
  int n = 0, i;
  DIR *d;
  struct dirent *e;
  struct stat st;
  title[0] = 0;
  id[0] = 0;
  *free_blocks = 664;
  if ( !iec_present( device ) ) return 0;
  strcpy( title, "TEST DISK" );
  strcpy( id, "ID 2A" );
  if ( !each ) return 1;
  device_dir( device, dir, sizeof( dir ) );
  d = opendir( dir );
  while ( ( e = readdir( d ) ) && n < 300 ) {
    if ( e->d_name[0] == '.' ) continue;
    names[n++] = strdup( e->d_name );
  }
  closedir( d );
  qsort( names, (size_t)n, sizeof( names[0] ), compare );
  for ( i = 0; i < n; ++i ) {
    char *dot = strrchr( names[i], '.' );
    int type = dot ? type_of( dot + 1 ) : -1;
    snprintf( path, sizeof( path ), "%s/%s", dir, names[i] );
    if ( !stat( path, &st ) && S_ISDIR( st.st_mode ) ) {
      if ( !each( names[i], CBM_TYPE_DIR, 0, context ) ) break;
      continue;
    }
    if ( type >= 0 ) {
      snprintf( name, sizeof( name ), "%.*s", (int)( dot - names[i] ), names[i] );
      snprintf( path, sizeof( path ), "%s/%s", dir, names[i] );
      stat( path, &st );
      *free_blocks = (u16)( *free_blocks - ( st.st_size / 254 + 1 ) );
      if ( !each( name, (u8)type, (u16)( st.st_size / 254 + 1 ), context ) ) break;
    }
  }
  for ( i = 0; i < n; ++i ) free( names[i] );
  set( "00, OK,00,00" );
  return 1;
}

static void file_path( u8 device, const char *name, u8 type, char *out, size_t size ) {
  char dir[1100];
  device_dir( device, dir, sizeof( dir ) );
  snprintf( out, size, "%s/%s.%s", dir, name, extensions[type & 3] );
}

u8 iec_open( u8 handle, u8 device, const char *name, u8 type ) {
  char path[2300];
  if ( !iec_present( device ) ) return 0;
  file_path( device, name, type, path, sizeof( path ) );
  if ( handle == IEC_WRITER ) {
    if ( !access( path, F_OK ) ) {
      set( "63,FILE EXISTS,00,00" );
      return 0;
    }
    files[1] = fopen( path, "wb" );
  }
  else {
    files[0] = fopen( path, "rb" );
    if ( !files[0] ) {
      set( "62,FILE NOT FOUND,00,00" );
      return 0;
    }
  }
  set( "00, OK,00,00" );
  return 1;
}

u16 iec_read( u8 *buffer, u16 length ) {
  if ( !files[0] ) return 0;
  return (u16)fread( buffer, 1, length, files[0] );
}

u8 iec_write( const u8 *data, u16 length ) {
  if ( !files[1] ) return 0;
  return fwrite( data, 1, length, files[1] ) == length;
}

void iec_close( u8 handle ) {
  int i = handle == IEC_WRITER;
  if ( files[i] ) fclose( files[i] );
  files[i] = 0;
}

static u8 change_dir( u8 device, const char *where ) {
  char dir[1100];
  struct stat st;
  char *slash;
  if ( !strcmp( where, "_" ) ) {
    slash = strrchr( cwd[device], '/' );
    if ( slash ) *slash = 0;
    return 1;
  }
  if ( strlen( cwd[device] ) + strlen( where ) + 2 > sizeof( cwd[device] ) ) return 0;
  device_dir( device, dir, sizeof( dir ) );
  strncat( dir, "/", sizeof( dir ) - strlen( dir ) - 1 );
  strncat( dir, where, sizeof( dir ) - strlen( dir ) - 1 );
  if ( stat( dir, &st ) || !S_ISDIR( st.st_mode ) ) return 0;
  strcat( cwd[device], "/" );
  strcat( cwd[device], where );
  return 1;
}

/* S0:NAME and R0:NEW=OLD on every type of the name, CD, MD, RD, N0 (removes
 * the files), XE+, I0 and V0 (nothing to do). Every command is noted in
 * iec_model_commands(), one a line. */
u8 iec_command( u8 device, const char *command ) {
  char a[2300], b[2300];
  int t, done = 0;
  if ( !iec_present( device ) ) return 0;
  strncat( commands, command, sizeof( commands ) - strlen( commands ) - 2 );
  strcat( commands, "\n" );
  if ( !strcmp( command, "CD//" ) ) {
    cwd[device][0] = 0;
    set( "00, OK,00,00" );
    return 1;
  }
  if ( !strncmp( command, "CD:", 3 ) ) {
    if ( change_dir( device, command + 3 ) ) {
      set( "00, OK,00,00" );
      return 1;
    }
    set( "62,FILE NOT FOUND,00,00" );
    return 0;
  }
  if ( !strncmp( command, "MD:", 3 ) || !strncmp( command, "RD:", 3 ) ) {
    device_dir( device, b, sizeof( b ) );
    snprintf( a, sizeof( a ), "%.2000s/%.250s", b, command + 3 );
    int failed;
    if ( command[0] == 'M' ) failed = mkdir( a, 0755 );
    else failed = rmdir( a );
    if ( failed ) {
      set( "62,FILE NOT FOUND,00,00" );
      return 0;
    }
    set( "00, OK,00,00" );
    return 1;
  }
  if ( !strcmp( command, "XE+" ) || !strcmp( command, "I0" ) || !strcmp( command, "V0" ) ) {
    set( "00, OK,00,00" );
    return 1;
  }
  if ( !strncmp( command, "N0:", 3 ) ) {
    DIR *d;
    struct dirent *e;
    device_dir( device, b, sizeof( b ) );
    d = opendir( b );
    while ( d && ( e = readdir( d ) ) ) {
      if ( e->d_name[0] == '.' ) continue;
      snprintf( a, sizeof( a ), "%.2000s/%.255s", b, e->d_name );
      unlink( a );
    }
    if ( d ) closedir( d );
    set( "00, OK,00,00" );
    return 1;
  }
  if ( !strncmp( command, "S0:", 3 ) ) {
    for ( t = 0; t < 4; ++t ) {
      file_path( device, command + 3, (u8)t, a, sizeof( a ) );
      if ( !unlink( a ) ) ++done;
    }
    {
      char text[48];
      snprintf( text, sizeof( text ), "01, FILES SCRATCHED,%02d,00", done );
      set( text );
    }
    return 1;
  }
  if ( !strncmp( command, "R0:", 3 ) ) {
    char new_name[64];
    const char *eq = strchr( command, '=' );
    if ( !eq ) {
      set( "30,SYNTAX ERROR,00,00" );
      return 0;
    }
    snprintf( new_name, sizeof( new_name ), "%.*s", (int)( eq - command - 3 ), command + 3 );
    for ( t = 0; t < 4; ++t ) {
      file_path( device, eq + 1, (u8)t, a, sizeof( a ) );
      file_path( device, new_name, (u8)t, b, sizeof( b ) );
      if ( !access( a, F_OK ) ) {
        if ( !access( b, F_OK ) ) {
          set( "63,FILE EXISTS,00,00" );
          return 0;
        }
        rename( a, b );
        set( "00, OK,00,00" );
        return 1;
      }
    }
    set( "62,FILE NOT FOUND,00,00" );
    return 0;
  }
  set( "31,SYNTAX ERROR,00,00" );
  return 0;
}
