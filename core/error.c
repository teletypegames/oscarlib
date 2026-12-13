#include <string.h>
#include "error.h"

#ifndef ERROR_MAX
#define ERROR_MAX 48
#endif

static char text[ERROR_MAX];

void error_clear( void ) {
  text[0] = 0;
}

void error_set( const char *from ) {
  strncpy( text, from, ERROR_MAX - 1 );
  text[ERROR_MAX - 1] = 0;
}

const char *error_text( void ) {
  return text;
}

u8 error_any( void ) {
  return text[0] != 0;
}
