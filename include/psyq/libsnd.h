/* Psy-Q's sound libraries (LIBSND, and the LIBSPU functions the game calls
   directly), as the game uses them: our own declarations, from the
   documented interface. */
#ifndef PSYQ_LIBSND_H
#define PSYQ_LIBSND_H

#include "common.h"

void SsInit(void);
void SsStart(void);
void SsStart2(void);
void SsSetTableSize(char *table, s16 s_max, s16 t_max);
void SsSetTickMode(s32 tick_mode);
void SsSeqCalledTbyT(void);
s16 SsVabOpenHead(u8 *addr, s16 vabid);
s16 SsVabOpenHeadSticky(u8 *addr, s16 vabid, u32 sbaddr);
s16 SsVabTransBody(u8 *addr, s16 vabid);
s16 SsVabTransCompleted(s16 immediate_flag);
void SsVabClose(s16 vabid);
void SsSetMVol(s16 voll, s16 volr);
void SsSetSerialAttr(char s_num, char attr, char mode);
void SsSetSerialVol(char s_num, s16 voll, s16 volr);
void SsSeqPlay(s16 seq_access_num, char play_mode, s16 l_count);
void SsSeqStop(s16 seq_access_num);
void SsSeqSetVol(s16 seq_access_num, s16 voll, s16 volr);
void SsSeqGetVol(s16 access_num, s16 seq_num, s16 *voll, s16 *volr);
void SsSepPlay(s16 sep_access_num, s16 seq_num, char play_mode, s16 l_count);
void SsSepStop(s16 sep_access_num, s16 seq_num);
void SsSepSetVol(s16 sep_access_num, s16 seq_num, s16 voll, s16 volr);
s16 SsUtKeyOnV(s16 voice, s16 vabId, s16 prog, s16 tone, s16 note, s16 fine, s16 voll, s16 volr);
s16 SsUtKeyOffV(s16 voice);
void SsUtAllKeyOff(s16 mode);
s16 SsUtGetVVol(s16 vc, s16 *voll, s16 *volr);
s16 SsUtSetVVol(s16 vc, s16 voll, s16 volr);
s16 SsUtGetDetVVol(s16 vc, s16 *detvoll, s16 *detvolr);
s16 SsUtSetDetVVol(s16 vc, s16 detvoll, s16 detvolr);

void SpuInit(void);
void SpuQuit(void);
void SpuSetNoiseVoice(s32 on_off, u32 voice_bit);
u32 SpuMalloc(s32 size);
void SpuFree(u32 addr);
#define SPU_MALLOC_RECSIZ 8 /* bytes of the table a block takes; and one block more */
s32 SpuInitMalloc(s32 num, char *top);
u32 SpuSetTransferStartAddr(u32 addr);
s32 SpuSetTransferMode(s32 mode);
s32 SpuIsTransferCompleted(s32 flag);

/* the voice functions: vab_pro is (VAB id << 8) | program, pitch is
   (note << 8) | fine; SsVoKeyOn returns the voices it keyed on, a bit each */
s32 SsVoKeyOn(s32 vab_pro, s32 pitch, u16 voll, u16 volr);
s32 SsVoKeyOff(s32 vab_pro, s32 pitch);

/* LIBSPU's attributes (libspu.h's SpuVolume, SpuVoiceAttr, SpuExtAttr,
   SpuCommonAttr) and its functions */
typedef struct SpuVolume {
    s16 left;
    s16 right;
} SpuVolume;

typedef struct SpuVoiceAttr {
    u32 voice; /* the voices, a bit each */
    u32 mask; /* the fields set, SPU_VOICE_* */
    SpuVolume volume;
    SpuVolume volmode;
    SpuVolume volumex;
    u16 pitch;
    u16 note;
    u16 sample_note;
    s16 envx;
    u32 addr;
    u32 loop_addr;
    s32 a_mode;
    s32 s_mode;
    s32 r_mode;
    u16 ar;
    u16 dr;
    u16 sr;
    u16 rr;
    u16 sl;
    u16 adsr1;
    u16 adsr2;
} SpuVoiceAttr;

typedef struct SpuExtAttr {
    SpuVolume volume;
    s32 reverb;
    s32 mix;
} SpuExtAttr;

typedef struct SpuCommonAttr {
    u32 mask; /* the fields set, SPU_COMMON_* */
    SpuVolume mvol;
    SpuVolume mvolmode;
    SpuVolume mvolx;
    SpuExtAttr cd;
    SpuExtAttr ext;
} SpuCommonAttr;

void SpuStart(void);
u32 SpuMallocWithStartAddr(u32 addr, s32 size);
void SpuSetKey(s32 on_off, u32 voice_bit);
u32 SpuSetIRQ(s32 on_off);
u32 SpuSetIRQAddr(u32 addr);
void (*SpuSetIRQCallback(void (*func)(void)))(void);
s32 SpuGetTransferMode(void);
void (*SpuSetTransferCallback(void (*func)(void)))(void);
void SpuSetCommonAttr(SpuCommonAttr *attr);
void SpuSetVoiceAttr(SpuVoiceAttr *arg);
void SpuNSetVoiceAttr(s32 vNum, SpuVoiceAttr *arg);
/* (LIBSPU's, not named: 0x300 bytes to the transfer address, as SpuWrite would) */
/* which of the voices reverberate; returns the ones that did */
u32 SpuSetReverbVoice(s32 on_off, u32 voice_bit);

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

s32 SpuSetReverb(s32 on_off);
s32 SpuSetReverbModeParam(SpuReverbAttr *attr);
void SpuSetReverbModeDepth(s16 left, s16 right);
s32 SpuReserveReverbWorkArea(s32 on_off);
s32 SpuClearReverbWorkArea(s32 mode);
void SpuSetVoiceVolume(s32 voice, s16 left, s16 right);
void SpuSetKeyOnWithAttr(SpuVoiceAttr *attr);
/* `size` bytes to where SpuSetTransferStartAddr() said; returns how many */
u32 SpuWrite(u8 *addr, u32 size);

#endif /* PSYQ_LIBSND_H */
