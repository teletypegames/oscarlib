/* The one failure of the program: the layer that fails sets it, the
 * controller that started the operation shows it. */
#ifndef OSCARLIB_ERROR_H
#define OSCARLIB_ERROR_H

#include "common.h"

void error_clear( void );
/* Keeps a copy of +text+ (cut at ERROR_MAX - 1 characters, 47 by default). */
void error_set( const char *text );
/* "" when there was no failure since error_clear. */
const char *error_text( void );
u8 error_any( void );

#endif
