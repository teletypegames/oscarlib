#include <string.h>
#include "model/cbm_name.h"
#include "model/entry.h"

char pet_to_ascii( u8 c ) {
  if ( c >= 0xC1 && c <= 0xDA ) return (char)( c - 0x60 );
  if ( c >= 0x61 && c <= 0x7A ) return (char)( c + 0x60 );
  return (char)c;
}

u8 ascii_to_pet( char c ) {
  u8 u = (u8)c;
  if ( u >= 0x61 && u <= 0x7A ) return (u8)( u + 0x60 );
  if ( u >= 0xC1 && u <= 0xDA ) return (u8)( u - 0x60 );
  return u;
}

void pet_name_to_ascii( const char *pet, char *ascii ) {
  while ( *pet ) *ascii++ = pet_to_ascii( (u8)*pet++ );
  *ascii = 0;
}

void ascii_name_to_pet( const char *ascii, char *pet ) {
  while ( *ascii ) *pet++ = (char)ascii_to_pet( *ascii++ );
  *pet = 0;
}

void cbm_name_for( const char *ascii, char *cbm, u8 *type ) {
  const char *dot = strrchr( ascii, '.' );
  u8 n = 0;
  char c;
  *type = CBM_TYPE_PRG;
  if ( dot && dot != ascii ) {
    char ext[4];
    u8 i;
    for ( i = 0; i < 3 && dot[1 + i]; ++i ) {
      c = dot[1 + i];
      if ( c >= 'a' && c <= 'z' ) c = (char)( c - 32 );
      ext[i] = c;
    }
    ext[i] = 0;
    if ( !strcmp( ext, "SEQ" ) ) *type = CBM_TYPE_SEQ;
    if ( !strcmp( ext, "USR" ) ) *type = CBM_TYPE_USR;
  }
  else {
    dot = 0;
  }
  while ( *ascii && ascii != dot && n < 16 ) cbm[n++] = *ascii++;
  cbm[n] = 0;
  cbm_clean( cbm, cbm );
}

void cbm_clean( const char *ascii, char *cbm ) {
  u8 n = 0;
  char c;
  while ( *ascii && n < 16 ) {
    c = *ascii++;
    if ( c >= 'a' && c <= 'z' ) c = (char)( c - 32 );
    if ( c == ',' || c == ':' || c == '*' || c == '?' || c == '=' || c == '"' || c == '@' ) c = '-';
    cbm[n++] = c;
  }
  cbm[n] = 0;
}

static const char *const type_names[4] = { "PRG", "SEQ", "USR", "REL" };

const char *cbm_type_name( u8 type ) {
  if ( type > CBM_TYPE_REL ) return "???";
  return type_names[type];
}
