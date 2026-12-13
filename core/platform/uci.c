#include <string.h>
#include "platform/uci.h"

static u8 uci_data[UCI_PACKET_MAX];
static u16 uci_data_length;
static char status_text[UCI_STATUS_MAX];

u8 *uci_reply( void ) {
  return uci_data;
}

u16 uci_reply_length( void ) {
  return uci_data_length;
}

const char *uci_status( void ) {
  return status_text;
}

/* Waits until the state is no longer Command Busy. patience 0 waits for good. */
static u8 wait_reply( u32 patience ) {
  u8 state;
  for ( ;; ) {
    state = uci_bus_read( UCI_CONTROL ) & UCI_STATE;
    if ( state != UCI_BUSY ) return state;
    if ( patience ) {
      if ( --patience == 0 ) return UCI_IDLE;
    }
  }
}

u8 uci_present( void ) {
  return uci_bus_read( UCI_COMMAND ) == UCI_IDENTITY;
}

void uci_reset( void ) {
  u16 guard = 2000;
  u8 state;
  uci_bus_write( UCI_CONTROL, UCI_CLR_ERR );
  while ( --guard ) {
    state = uci_bus_read( UCI_CONTROL ) & UCI_STATE;
    if ( state == UCI_IDLE ) return;
    if ( state == UCI_BUSY ) continue;
    uci_bus_write( UCI_CONTROL, UCI_ABORT );
    while ( ( uci_bus_read( UCI_CONTROL ) & UCI_ABORT_P ) && --guard ) {
    }
    if ( !guard ) return;
    uci_bus_write( UCI_CONTROL, UCI_DATA_ACC );
  }
}

u8 uci_send( const u8 *command, u16 length, u32 patience ) {
  if ( wait_reply( UCI_LONG ) != UCI_IDLE ) uci_reset();
  if ( uci_bus_read( UCI_CONTROL ) & UCI_ERROR ) uci_bus_write( UCI_CONTROL, UCI_CLR_ERR );
  uci_bus_push( command, length );
  uci_bus_write( UCI_CONTROL, UCI_PUSH_CMD );
  if ( uci_bus_read( UCI_CONTROL ) & UCI_ERROR ) {
    uci_bus_write( UCI_CONTROL, UCI_CLR_ERR );
    status_text[0] = 0;
    return UCI_IDLE;
  }
  return wait_reply( patience );
}

void uci_read_packet( void ) {
  u8 n = 0;
  uci_data_length = uci_bus_pull( uci_data );
  while ( uci_bus_read( UCI_CONTROL ) & UCI_STAT_AV ) {
    char c = (char)uci_bus_read( UCI_STATUS_DATA );
    if ( n < UCI_STATUS_MAX - 1 ) status_text[n++] = c;
  }
  status_text[n] = 0;
}

u8 uci_accept( u8 state, u32 patience ) {
  u16 guard = 60000U;
  uci_bus_write( UCI_CONTROL, UCI_DATA_ACC );
  while ( ( uci_bus_read( UCI_CONTROL ) & UCI_ACCEPTED ) && --guard ) {
  }
  if ( state != UCI_MORE ) return UCI_IDLE;
  return wait_reply( patience );
}

void uci_abort( void ) {
  u16 guard = 60000U;
  if ( !( uci_bus_read( UCI_CONTROL ) & UCI_LAST ) ) return;
  uci_bus_write( UCI_CONTROL, UCI_ABORT );
  while ( ( uci_bus_read( UCI_CONTROL ) & UCI_ABORT_P ) && --guard ) {
  }
  if ( ( uci_bus_read( UCI_CONTROL ) & UCI_STATE ) != UCI_IDLE ) uci_reset();
}

u8 uci_status_ok( void ) {
  return status_text[0] == '0' && ( status_text[1] == '0' || status_text[1] == '1' );
}

const char *uci_status_text( void ) {
  const char *text = status_text;
  if ( text[0] >= '0' && text[0] <= '9' && text[1] >= '0' && text[1] <= '9' && text[2] == ',' ) text += 3;
  if ( !text[0] ) return "ULTIMATE ERROR";
  return text;
}

u8 uci_call( const u8 *command, u16 length, u32 patience ) {
  u8 state = uci_send( command, length, patience );
  if ( state == UCI_IDLE ) {
    uci_data_length = 0;
    strcpy( status_text, "99,NO REPLY" );
    return 0;
  }
  uci_read_packet();
  if ( state == UCI_MORE ) uci_abort();
  else uci_accept( state, UCI_QUICK );
  return uci_status_ok();
}
