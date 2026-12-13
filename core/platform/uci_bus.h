/* The four registers of the Ultimate Command Interface ($DF1C-$DF1F). The
 * C64 implementation touches them; the host one is a model of the gateware
 * with DOS and network targets behind it (the tests). */
#ifndef OSCARLIB_UCI_BUS_H
#define OSCARLIB_UCI_BUS_H

#include "common.h"

#define UCI_CONTROL 0
#define UCI_COMMAND 1
#define UCI_RESPONSE 2
#define UCI_STATUS_DATA 3

#define UCI_PACKET_MAX 896

u8 uci_bus_read( u8 offset );
void uci_bus_write( u8 offset, u8 value );
/* Reads response bytes while DATA_AV into +buffer+ (at most UCI_PACKET_MAX);
 * returns the count. */
u16 uci_bus_pull( u8 *buffer );
/* Writes +length+ bytes to the command register. */
void uci_bus_push( const u8 *bytes, u16 length );

#endif
