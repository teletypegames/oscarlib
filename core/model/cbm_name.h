/* CBM file names are PETSCII, the program works in ASCII. The mapping is a
 * swap, so it is lossless: PETSCII $41-$5A (the plain letters, upper case on
 * screen) are ASCII A-Z unchanged, PETSCII $C1-$DA (shifted letters) are
 * ASCII a-z, and PETSCII $61-$7A (graphics) go to $C1-$DA and back. */
#ifndef OSCARLIB_CBM_NAME_H
#define OSCARLIB_CBM_NAME_H

#include "common.h"

char pet_to_ascii( u8 c );
u8 ascii_to_pet( char c );
void pet_name_to_ascii( const char *pet, char *ascii );
void ascii_name_to_pet( const char *ascii, char *pet );

/* A CBM name for an ASCII file name from the SD card: without the extension,
 * cleaned as cbm_clean; +type+ (CBM_*) from the extension (SEQ, USR, else
 * PRG). */
void cbm_name_for( const char *ascii, char *cbm, u8 *type );
/* Upper case, '-' for what the CBM DOS does not take (, : * ? = " @), at most
 * 16 characters. +cbm+ may be +ascii+. */
void cbm_clean( const char *ascii, char *cbm );
/* "PRG", "SEQ", "USR", "REL" for a CBM_* type. */
const char *cbm_type_name( u8 type );

#endif
