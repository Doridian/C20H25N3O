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
/* the console started again */
void _boot(void) __attribute__((noreturn));
/* what OpenEvent()'s handler is: the kernel leaves the event's class in the
   first argument, which N2O's only one looks at (func_8004CB54) */
typedef s32 (*PortEventHandler)(u32 desc);

/* ---- LIBCARD ---- */
/* until the last operation on port `chan` has ended */
s32 _card_wait(s32 chan);

/* ---- LIBTAP: the controllers, each through a multitap or straight ---- */
void InitTAP(u8 *bufA, s32 lenA, u8 *bufB, s32 lenB);
s32 StartTAP(void);
void StopTAP(void);
/* what is sent to each controller while it is read: the buffer's first byte
   not 0, then the bytes after the poll's 01 42 00 */
void SendTAP(u8 *bufA, s32 lenA, u8 *bufB, s32 lenB);

/* ---- LIBCD ---- */
/* CdlComplete: the drive has a disc and is ready */
s32 CdDiskReady(s32 mode);
/* the CD-ROM interrupt's part for the streams (libcd_stream.c needs none) */
void StCdInterrupt(void);

/* ---- LIBGTE ---- */
void SetLightMatrix(MATRIX *m);
void SetFarColor(s32 rfc, s32 gfc, s32 bfc);
/* RotMatrixZYX() and RotMatrix() with the GTE's multiplications (IR0-IR3,
   MAC1-MAC3 and the colour FIFO change) */
MATRIX *RotMatrixZYX_gte(SVECTOR *r, MATRIX *m);
MATRIX *RotMatrix_gte(SVECTOR *r, MATRIX *m);

/* ---- LIBSPU ---- */
/* the attributes' masks (SpuVoiceAttr, SpuCommonAttr, SpuReverbAttr) */
#define SPU_REV_MODE      (1 << 0)
#define SPU_REV_DEPTHL    (1 << 1)
#define SPU_REV_DEPTHR    (1 << 2)
#define SPU_REV_DELAYTIME (1 << 3)
#define SPU_REV_FEEDBACK  (1 << 4)
#define SPU_VOICE_VOLL       (1 << 0)
#define SPU_VOICE_VOLR       (1 << 1)
#define SPU_VOICE_VOLMODEL   (1 << 2)
#define SPU_VOICE_VOLMODER   (1 << 3)
#define SPU_VOICE_PITCH      (1 << 4)
#define SPU_VOICE_NOTE       (1 << 5)
#define SPU_VOICE_SAMPLE_NOTE (1 << 6)
#define SPU_VOICE_WDSA       (1 << 7)
#define SPU_VOICE_ADSR_AMODE (1 << 8)
#define SPU_VOICE_ADSR_SMODE (1 << 9)
#define SPU_VOICE_ADSR_RMODE (1 << 10)
#define SPU_VOICE_ADSR_AR    (1 << 11)
#define SPU_VOICE_ADSR_DR    (1 << 12)
#define SPU_VOICE_ADSR_SR    (1 << 13)
#define SPU_VOICE_ADSR_RR    (1 << 14)
#define SPU_VOICE_ADSR_SL    (1 << 15)
#define SPU_VOICE_LSAX       (1 << 16)
#define SPU_VOICE_ADSR_ADSR1 (1 << 17)
#define SPU_VOICE_ADSR_ADSR2 (1 << 18)
#define SPU_COMMON_MVOLL     (1 << 0)
#define SPU_COMMON_MVOLR     (1 << 1)
#define SPU_COMMON_MVOLMODEL (1 << 2)
#define SPU_COMMON_MVOLMODER (1 << 3)
#define SPU_COMMON_CDVOLL    (1 << 6)
#define SPU_COMMON_CDVOLR    (1 << 7)
#define SPU_COMMON_CDREV     (1 << 8)
#define SPU_COMMON_CDMIX     (1 << 9)
#define SPU_COMMON_EXTVOLL   (1 << 10)
#define SPU_COMMON_EXTVOLR   (1 << 11)
#define SPU_COMMON_EXTREV    (1 << 12)
#define SPU_COMMON_EXTMIX    (1 << 13)

typedef struct SpuReverbAttr {
    u32 mask; /* 0: all of it */
    s32 mode; /* 0-9; | 0x100: the work area cleared too */
    SpuVolume depth;
    s32 delay;    /* 0-127, modes 7 and 8 */
    s32 feedback; /* the same */
} SpuReverbAttr;

s32 _SpuInit(s32 mode);
s32 SpuSetReverb(s32 on_off);
s32 SpuSetReverbModeParam(SpuReverbAttr *attr);
void SpuSetReverbModeDepth(s16 left, s16 right);
s32 SpuReserveReverbWorkArea(s32 on_off);
s32 SpuClearReverbWorkArea(s32 mode);
void SpuSetVoiceVolume(s32 voice, s16 left, s16 right);
void SpuSetKeyOnWithAttr(SpuVoiceAttr *attr);
/* `size` bytes to where SpuSetTransferStartAddr() said, as SpuWrite() */
u32 _spu_Fw(u8 *addr, u32 size);

#endif /* PSYQ_MORE_H */
