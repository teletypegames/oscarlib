#include "model/entry.h"

u8 entry_is_dir( const Entry *entry ) {
  return ( entry->attrib & ENTRY_DIR ) != 0;
}

u8 entry_is_parent( const Entry *entry ) {
  return entry->name[0] == '.' && entry->name[1] == '.' && entry->name[2] == 0;
}

u8 entry_type( const Entry *entry ) {
  return (u8)( entry->attrib >> 6 );
}

u8 entry_file_attrib( u8 type ) {
  if ( type == CBM_TYPE_DIR ) return ENTRY_DIR;
  return (u8)( ENTRY_ARCHIVE | ( type << 6 ) );
}
