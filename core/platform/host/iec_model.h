/* The host's drives for the tests: device N is the folder IEC<N> under
 * +folder+, a file "NAME" of type PRG the host file "NAME.PRG". */
#ifndef OSCARLIB_IEC_MODEL_H
#define OSCARLIB_IEC_MODEL_H

void iec_model_start( const char *folder );
/* The DOS commands sent since the start, one a line. */
const char *iec_model_commands( void );

#endif
