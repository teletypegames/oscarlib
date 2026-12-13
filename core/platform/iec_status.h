/* The drive status both IEC implementations keep (a helper of
 * the port, shared by platform/c64 and platform/host). */
#ifndef OSCARLIB_IEC_STATUS_H
#define OSCARLIB_IEC_STATUS_H

#include "common.h"

void iec_set_status( const char *ascii );

#endif
