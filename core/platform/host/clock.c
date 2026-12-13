#include "platform/clock.h"

static u16 ticks;

u16 clock_ticks( void ) {
  ticks += 10;
  return ticks;
}
