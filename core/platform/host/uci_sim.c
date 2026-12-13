#include <string.h>
#include "platform/uci.h"
#include "platform/host/uci_sim.h"

static u8 command[UCI_PACKET_MAX + 1];
static u16 command_length;
static u8 response[UCI_PACKET_MAX + 4];
static u16 response_length, response_at;
static char status[UCI_STATUS_MAX];
static u16 status_length, status_at;
static u8 state, error_flag, enabled;
static const UciSimTarget *targets[UCI_SIM_TARGETS];
static u8 current;
static u16 commands;

void uci_sim_start( void ) {
  u8 i;
  command_length = response_length = response_at = status_length = status_at = 0;
  state = UCI_IDLE;
  error_flag = 0;
  enabled = 1;
  current = 0;
  commands = 0;
  for ( i = 0; i < UCI_SIM_TARGETS; ++i ) targets[i] = 0;
}

void uci_sim_target( u8 id, const UciSimTarget *target ) {
  if ( id < UCI_SIM_TARGETS ) targets[id] = target;
}

void uci_sim_enable( u8 on ) {
  enabled = on;
}

void uci_sim_status( const char *text ) {
  u16 n = 0;
  while ( text[n] && n < UCI_STATUS_MAX - 1 ) {
    status[n] = text[n];
    ++n;
  }
  status[n] = 0;
  status_length = n;
  status_at = 0;
}

void uci_sim_data( const void *data, u16 length ) {
  memcpy( response, data, length );
  response_length = length;
  response_at = 0;
}

u8 uci_sim_state( void ) {
  return state;
}

void uci_sim_leave_more( void ) {
  uci_sim_data( "XX", 2 );
  uci_sim_status( "00,OK" );
  state = UCI_MORE;
  current = 0;
}

u16 uci_sim_commands( void ) {
  return commands;
}

static const UciSimTarget *target( void ) {
  if ( current < UCI_SIM_TARGETS ) return targets[current];
  return 0;
}

static void push( void ) {
  const UciSimTarget *t;
  u8 last = 1;
  ++commands;
  response_length = response_at = 0;
  command[command_length] = 0;
  current = command[0];
  t = target();
  if ( t && t->command ) last = t->command( command, command_length );
  else uci_sim_status( "99,UNKNOWN TARGET" );
  command_length = 0;
  if ( last ) state = UCI_LAST;
  else state = UCI_MORE;
}

static void next_packet( void ) {
  const UciSimTarget *t = target();
  u8 last = 1;
  if ( t && t->next ) last = t->next();
  else uci_sim_status( "" );
  if ( last ) state = UCI_LAST;
  else state = UCI_MORE;
}

u8 uci_bus_read( u8 offset ) {
  switch ( offset ) {
    case UCI_CONTROL: {
      u8 value = state;
      if ( response_at < response_length ) value |= UCI_DATA_AV;
      if ( status_at < status_length ) value |= UCI_STAT_AV;
      if ( error_flag ) value |= UCI_ERROR;
      return value;
    }
    case UCI_COMMAND:
      if ( enabled ) return UCI_IDENTITY;
      return 0xFF;
    case UCI_RESPONSE:
      if ( response_at < response_length ) return response[response_at++];
      return 0;
    default:
      if ( status_at < status_length ) return (u8)status[status_at++];
      return 0;
  }
}

void uci_bus_write( u8 offset, u8 value ) {
  const UciSimTarget *t;
  if ( offset == UCI_COMMAND ) {
    if ( command_length < UCI_PACKET_MAX ) command[command_length++] = value;
    return;
  }
  if ( offset != UCI_CONTROL ) return;
  if ( value & UCI_CLR_ERR ) error_flag = 0;
  if ( value & UCI_ABORT ) {
    t = target();
    if ( t && t->abort ) t->abort();
    response_length = response_at = status_length = status_at = 0;
    state = UCI_IDLE;
  }
  if ( value & UCI_DATA_ACC ) {
    response_length = response_at = status_length = status_at = 0;
    if ( state == UCI_MORE ) next_packet();
    else if ( state == UCI_LAST ) state = UCI_IDLE;
  }
  if ( value & UCI_PUSH_CMD ) {
    if ( state != UCI_IDLE ) {
      error_flag = 1;
      command_length = 0;
    }
    else {
      push();
    }
  }
}

u16 uci_bus_pull( u8 *buffer ) {
  u16 n = 0;
  while ( ( uci_bus_read( UCI_CONTROL ) & UCI_DATA_AV ) && n < UCI_PACKET_MAX )
    buffer[n++] = uci_bus_read( UCI_RESPONSE );
  return n;
}

void uci_bus_push( const u8 *bytes, u16 length ) {
  u16 i;
  for ( i = 0; i < length; ++i ) uci_bus_write( UCI_COMMAND, bytes[i] );
}
