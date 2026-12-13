/* One line of a disk's directory as a drive sends it for LOAD"$": its
 * number (the blocks, or the blocks free on the last line) and its text,
 * PETSCII up to the zero:
 *
 *   header   {RVS ON}"DISK NAME       " ID 2A
 *   file        "NAME"            PRG   (a '*' before the type: not
 *                                        closed; a '<' after it: locked;
 *                                        DIR and CBM: a folder, a
 *                                        partition)
 *   last     BLOCKS FREE. */
#ifndef OSCARLIB_CBM_DIR_H
#define OSCARLIB_CBM_DIR_H

#include "common.h"

#define DIR_OTHER 0
#define DIR_HEADER 1
#define DIR_FILE 2
#define DIR_FREE 3

#define DIR_NAME_MAX 17
#define DIR_ID_MAX 6

typedef struct {
  u8 kind;
  /* PETSCII as on the disk, without the quotes. */
  char name[DIR_NAME_MAX];
  /* The disk ID and DOS type ("ID 2A", a header line). */
  char id[DIR_ID_MAX];
  /* A CBM_TYPE_* of model/entry.h (a file line). */
  u8 type;
  u16 blocks;
} DirLine;

/* Reads the line +text+ of the number +number+ into +line+; returns its
 * kind (DIR_OTHER for a DEL file or a line it does not know). */
u8 cbm_dir_line( u16 number, const u8 *text, DirLine *line );

#endif
