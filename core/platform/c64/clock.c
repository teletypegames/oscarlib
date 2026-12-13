#include "platform/clock.h"

#define JIFFY_MID ( *(volatile u8 *)0xA1 )
#define JIFFY_LOW ( *(volatile u8 *)0xA2 )

u16 clock_ticks( void ) {
  u16 a, b;
  do {
    a = (u16)( ( JIFFY_MID << 8 ) | JIFFY_LOW );
    b = (u16)( ( JIFFY_MID << 8 ) | JIFFY_LOW );
  } while ( a != b );
  return a;
}
