/* C20H25N3O: the Psy-Q functions the three programs call that
   include/psyq/ doesn't declare, as port/psyq defines them (docs/PORT.md,
   "Psy-Q's libraries").  From the libraries' documented interfaces. */
#ifndef PSYQ_MORE_H
#define PSYQ_MORE_H

#include "common.h"
#include "psyq/libapi.h"
#include "psyq/libgte.h"
#include "psyq/libsnd.h"

/* ---- LIBAPI ---- */
/* (the BIOS's, not the host's of the same name) */
#define lseek port_bios_lseek
/* the file's position; whence 0: from its start, 1: from where it is.  The
   new position, -1 when there is no such file */
s32 lseek(s32 fd, s32 offset, s32 whence);
/* "bu00:" or "bu10:": the memory card formatted; 1 when it is */
s32 format(char *device);
/* what OpenEvent()'s handler is: the kernel leaves the event's class in the
   first argument, which N2O's only one looks at (func_8004CB54) */
typedef s32 (*PortEventHandler)(u32 desc);

/* ---- LIBCARD ---- */
/* until the last operation on port `chan` has ended */
s32 _card_wait(s32 chan);

/* ---- LIBCD ---- */
/* CdlComplete: the drive has a disc and is ready */
s32 CdDiskReady(s32 mode);

/* ---- LIBGTE ---- */
void SetLightMatrix(MATRIX *m);
void SetFarColor(s32 rfc, s32 gfc, s32 bfc);
/* RotMatrixZYX() and RotMatrix() with the GTE's multiplications (IR0-IR3,
   MAC1-MAC3 and the colour FIFO change) */
MATRIX *RotMatrixZYX_gte(SVECTOR *r, MATRIX *m);
MATRIX *RotMatrix_gte(SVECTOR *r, MATRIX *m);

/* ---- LIBSPU ---- */
s32 _SpuInit(s32 mode);
/* `size` bytes to where SpuSetTransferStartAddr() said, as SpuWrite() */
u32 _spu_Fw(u8 *addr, u32 size);

#endif /* PSYQ_MORE_H */
