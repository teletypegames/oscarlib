/* The Ultimate Command Interface: four registers at $DF1C-$DF1F.
 *
 * A command is written byte by byte to $DF1D and pushed; the Ultimate answers
 * with one or more packets (state Data Last or Data More), each read from the
 * data and status queues and released with DATA_ACC. Releasing a Data More
 * packet makes the Ultimate prepare the next one.
 *
 * Source: "Ultimate Command Interface - Register API" 1.1 (Gideon Zweijtzer,
 * 2026-03-08) and software/6502/unsorted/uci_wedge.s of GideonZ/1541ultimate. */
#ifndef OSCARLIB_UCI_H
#define OSCARLIB_UCI_H

#include "common.h"
#include "platform/uci_bus.h"

#define UCI_IDENTITY 0xC9

#define UCI_PUSH_CMD 0x01
#define UCI_DATA_ACC 0x02
#define UCI_ABORT 0x04
#define UCI_CLR_ERR 0x08

#define UCI_DATA_AV 0x80
#define UCI_STAT_AV 0x40
#define UCI_STATE 0x30
#define UCI_ERROR 0x08
#define UCI_ABORT_P 0x04
#define UCI_ACCEPTED 0x02

#define UCI_IDLE 0x00
#define UCI_BUSY 0x10
#define UCI_LAST 0x20
#define UCI_MORE 0x30

#define UCI_STATUS_MAX 80

/* Ticks of patience: UCI_QUICK for a command that answers at once, UCI_LONG
 * for one that works on the card, UCI_FOREVER for a copy or a delete that may
 * take minutes. */
#define UCI_QUICK 20000UL
#define UCI_LONG 400000UL
#define UCI_FOREVER 0UL

/* The data and the status text of the last packet read. */
u8 *uci_reply( void );
u16 uci_reply_length( void );
const char *uci_status( void );

/* 1 when $DF1D reads $C9: the Command Interface is turned on. */
u8 uci_present( void );

/* Leaves a half-read reply behind (another program, a reset): back to idle. */
void uci_reset( void );

/* Pushes a command and waits for the first packet; returns its state
 * (UCI_LAST or UCI_MORE), or UCI_IDLE when the Ultimate did not answer. */
u8 uci_send( const u8 *command, u16 length, u32 patience );

/* Reads the packet in hand (uci_reply, uci_status). */
void uci_read_packet( void );

/* Releases the packet in hand; after a Data More packet waits for the next
 * one and returns its state, otherwise returns UCI_IDLE. */
u8 uci_accept( u8 state, u32 patience );

/* Stops a reply that is still sending packets. */
void uci_abort( void );

/* One command, one packet: send, read, release. Returns 1 when the status is
 * a success ("00" or "01"). */
u8 uci_call( const u8 *command, u16 length, u32 patience );

/* The status without its number: "82,FILE NOT FOUND" -> "FILE NOT FOUND". */
const char *uci_status_text( void );

/* 1 when the status starts with "00" or "01" (01 = directory empty). */
u8 uci_status_ok( void );

#endif
