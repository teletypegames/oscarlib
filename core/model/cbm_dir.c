#include <string.h>
#include "model/cbm_dir.h"
#include "model/entry.h"

#define QUOTE 0x22
#define RVS_ON 0x12

static u8 is( const u8 *at, const char *word ) {
  return !memcmp( at, word, strlen( word ) );
}

u8 cbm_dir_line( u16 number, const u8 *text, DirLine *line ) {
  const u8 *p = text;
  u8 n = 0, header = 0;
  line->kind = DIR_OTHER;
  line->name[0] = 0;
  line->id[0] = 0;
  line->type = CBM_TYPE_PRG;
  line->blocks = number;
  while ( *p == ' ' || *p == RVS_ON ) {
    if ( *p == RVS_ON ) header = 1;
    ++p;
  }
  if ( *p != QUOTE ) {
    if ( is( p, "BLOCKS" ) ) line->kind = DIR_FREE;
    return line->kind;
  }
  ++p;
  while ( *p && *p != QUOTE && n < DIR_NAME_MAX - 1 ) line->name[n++] = (char)*p++;
  line->name[n] = 0;
  if ( *p != QUOTE ) return DIR_OTHER;
  ++p;
  if ( header ) {
    if ( *p == ' ' ) ++p;
    n = 0;
    while ( *p && n < DIR_ID_MAX - 1 ) line->id[n++] = (char)*p++;
    line->id[n] = 0;
    line->kind = DIR_HEADER;
    return DIR_HEADER;
  }
  while ( *p == ' ' || *p == '*' ) ++p;
  if ( is( p, "PRG" ) ) line->type = CBM_TYPE_PRG;
  else if ( is( p, "SEQ" ) ) line->type = CBM_TYPE_SEQ;
  else if ( is( p, "USR" ) ) line->type = CBM_TYPE_USR;
  else if ( is( p, "REL" ) ) line->type = CBM_TYPE_REL;
  else if ( is( p, "DIR" ) || is( p, "CBM" ) ) line->type = CBM_TYPE_DIR;
  else return DIR_OTHER;
  line->kind = DIR_FILE;
  return DIR_FILE;
}
