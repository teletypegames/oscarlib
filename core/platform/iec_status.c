#include <string.h>
#include "platform/iec.h"
#include "platform/iec_status.h"

#define STATUS_MAX 48

static char status[STATUS_MAX];
static char text[STATUS_MAX];

void iec_set_status( const char *ascii ) {
  strncpy( status, ascii, STATUS_MAX - 1 );
  status[STATUS_MAX - 1] = 0;
}

const char *iec_status( void ) {
  return status;
}

u8 iec_status_code( void ) {
  if ( status[0] < '0' || status[0] > '9' || status[1] < '0' || status[1] > '9' ) return 99;
  return (u8)( ( status[0] - '0' ) * 10 + ( status[1] - '0' ) );
}

const char *iec_status_text( void ) {
  const char *p = strchr( status, ',' );
  u8 n = 0;
  if ( !p ) p = status;
  else ++p;
  while ( *p && *p != ',' && n < STATUS_MAX - 1 ) text[n++] = *p++;
  text[n] = 0;
  if ( !text[0] ) strcpy( text, "DRIVE ERROR" );
  return text;
}
