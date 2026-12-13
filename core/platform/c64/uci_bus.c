#include "platform/uci_bus.h"

#define REGISTER( o ) ( *(volatile u8 *)( 0xDF1C + ( o ) ) )

/* DATA_AV is bit 7 of the control register. */
#define DATA_AV 0x80

u8 uci_bus_read( u8 offset ) {
  return REGISTER( offset );
}

void uci_bus_write( u8 offset, u8 value ) {
  REGISTER( offset ) = value;
}

u16 uci_bus_pull( u8 *buffer ) {
  u16 n = 0;
  while ( ( REGISTER( UCI_CONTROL ) & DATA_AV ) && n < UCI_PACKET_MAX ) buffer[n++] = REGISTER( UCI_RESPONSE );
  return n;
}

void uci_bus_push( const u8 *bytes, u16 length ) {
  while ( length ) {
    REGISTER( UCI_COMMAND ) = *bytes++;
    --length;
  }
}
