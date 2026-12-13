/* The Ultimate Command Interface's registers for the tests, on the host and
 * on Oscar64's emulator: the state machine of the "Register API" 1.1
 * document (command, response and status queues, the IDLE / LAST / MORE
 * states, PUSH_CMD, DATA_ACC, ABORT, CLR_ERR) as platform/uci_bus.h. What a
 * command does is a target's: a test registers a handler for each target
 * byte ($01, $02 DOS, $03 network ...); a command to a target without one
 * answers "99,UNKNOWN TARGET". */
#ifndef OSCARLIB_UCI_SIM_H
#define OSCARLIB_UCI_SIM_H

#include "common.h"

/* A target. +command+ runs a pushed command (the target byte first, a zero
 * after its last byte) with uci_sim_data and uci_sim_status, and gives 1
 * when that is the whole answer, 0 when more packets follow (state MORE);
 * +next+ prepares the next packet after DATA_ACC, 1 on the last one;
 * +abort+ drops what was being sent. +next+ and +abort+ may be 0. */
typedef struct {
  u8 ( *command )( const u8 *command, u16 length );
  u8 ( *next )( void );
  void ( *abort )( void );
} UciSimTarget;

#define UCI_SIM_TARGETS 8

/* A fresh interface: on, idle, queues empty, no target, no command counted. */
void uci_sim_start( void );
/* Handles target +id+ (1 to UCI_SIM_TARGETS - 1) with +target+ (kept, not copied). */
void uci_sim_target( u8 id, const UciSimTarget *target );
/* Off: $DF1D does not read the identity, as with the interface turned off. */
void uci_sim_enable( u8 on );
/* The answer of the command being run: its status text and its data. */
void uci_sim_status( const char *text );
void uci_sim_data( const void *data, u16 length );
/* The state bits (UCI_IDLE, UCI_LAST, UCI_MORE). */
u8 uci_sim_state( void );
/* Leaves a reply half read, as another program or a reset might: data
 * "XX", status "00,OK", state MORE, with no target to send more. */
void uci_sim_leave_more( void );
/* The commands pushed since uci_sim_start. */
u16 uci_sim_commands( void );

#endif
