/* C20H25N3O: libspu.c's own declarations (not the game's business: that
   is include/psyq/libsnd.h, whose structs these are, in the port's own
   types).  The types are Psy-Q's documented ones (LIBSPU.H's), as the
   library's code uses them. */
#ifndef PORT_SPU_LIBSPU_INT_H
#define PORT_SPU_LIBSPU_INT_H

#include <stdint.h>

#include "spu.h"

typedef struct SpuVolume {
    int16_t left, right;
} SpuVolume;

typedef struct SpuExtAttr {
    SpuVolume volume;
    int32_t reverb;
    int32_t mix;
} SpuExtAttr;

typedef struct SpuCommonAttr {
    uint32_t mask;
    SpuVolume mvol;
    SpuVolume mvolmode;
    SpuVolume mvolx;
    SpuExtAttr cd;
    SpuExtAttr ext;
} SpuCommonAttr;

typedef struct SpuVoiceAttr {
    uint32_t voice;
    uint32_t mask;
    SpuVolume volume;
    SpuVolume volmode;
    SpuVolume volumex;
    uint16_t pitch;
    uint16_t note;
    uint16_t sample_note;
    int16_t envx;
    uint32_t addr;
    uint32_t loop_addr;
    int32_t a_mode;
    int32_t s_mode;
    int32_t r_mode;
    uint16_t ar, dr, sr, rr, sl;
    uint16_t adsr1, adsr2;
} SpuVoiceAttr;

typedef struct SpuReverbAttr {
    uint32_t mask;
    int32_t mode;
    SpuVolume depth;
    int32_t delay;
    int32_t feedback;
} SpuReverbAttr;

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

#define SPU_VOICE(v, r) ((unsigned)(v) * 0x10 + (r))

/* the library's functions, in the order of libspu.c */
int32_t _SpuInit(int32_t mode);
void SpuInit(void);
void SpuStart(void);
void SpuQuit(void);
void SpuSetCommonAttr(SpuCommonAttr *attr);
int32_t _SpuSetAnyVoice(int32_t on_off, uint32_t bits, int32_t reg_lo, int32_t reg_hi);
void SpuSetNoiseVoice(int32_t on_off, uint32_t voice_bit);
uint32_t SpuSetReverbVoice(int32_t on_off, uint32_t voice_bit);
void SpuSetKey(int32_t on_off, uint32_t voice_bit);
uint32_t SpuSetIRQ(int32_t on_off);
uint32_t SpuSetIRQAddr(uint32_t addr);
void (*SpuSetIRQCallback(void (*func)(void)))(void);
void SpuSetVoiceAttr(SpuVoiceAttr *arg);
void SpuNSetVoiceAttr(int32_t voice, SpuVoiceAttr *arg);
int32_t SpuSetTransferMode(int32_t mode);
int32_t SpuGetTransferMode(void);
void (*SpuSetTransferCallback(void (*func)(void)))(void);
uint32_t SpuSetTransferStartAddr(uint32_t addr);
void _spu_setInTransfer(int32_t mode);
int32_t _spu_getInTransfer(void);
int32_t SpuIsTransferCompleted(int32_t flag);
uint32_t SpuWrite(uint8_t *addr, uint32_t size);
uint32_t SpuRead(uint8_t *addr, uint32_t size);
int32_t SpuInitMalloc(int32_t num, char *top);
uint32_t SpuMalloc(int32_t size);
uint32_t SpuMallocWithStartAddr(uint32_t addr, int32_t size);
void SpuFree(uint32_t addr);
int32_t SpuReserveReverbWorkArea(int32_t on_off);
int32_t SpuClearReverbWorkArea(int32_t mode);
int32_t SpuSetReverb(int32_t on_off);
void SpuSetReverbModeDepth(int16_t left, int16_t right);
int32_t SpuSetReverbModeParam(SpuReverbAttr *attr);
void SpuSetVoiceVolume(int32_t voice, int16_t left, int16_t right);
void SpuSetKeyOnWithAttr(SpuVoiceAttr *attr);
uint32_t _spu_Fw(uint8_t *addr, uint32_t size);

#endif /* PORT_SPU_LIBSPU_INT_H */
