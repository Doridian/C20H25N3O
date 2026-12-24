#include "common.h"
#include "new/1420.h"
#include "new/AEC.h"
#include "psyq/libcd.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"
#include "psyq/libpress.h"
#include "psyq/libsnd.h"
#include "psyq/libtap.h"
#ifdef TARGET_PC
#include "port_intro.h"
#endif

/* a movie's sectors begin with its frame's width and height */
#define STHEADER_WIDTH 8
#define STHEADER_HEIGHT 9

/* the frames of a movie before a button ends it: three seconds */
#if VERSION_EU
#define SKIP_AFTER 150
#else
#define SKIP_AFTER 180
#endif

#define SPIN_LIMIT 0x7FFFFF
#ifdef TARGET_PC
/* the turns of such a wait in a vertical blank's time on the PlayStation, by
   its instructions (some 12 cycles a turn, and 60 with StGetNext()) */
#define SPINS_A_BLANK 47000
#define GETS_A_BLANK 9000
#endif

static const char D_new_80071ED0[] = "\\FOX.SXA;1";
static const char D_new_80071EDC[] = "\\N2O.SXA;1";
static const char D_new_80071EE8[] = "\\N2OEND.SXA;1";
static const char D_new_80071EF8[] = "\\CRYSTAL.SXA;1";
char *D_new_8005EB74[4] = {
    (char *) D_new_80071ED0, (char *) D_new_80071EDC, (char *) D_new_80071EE8, (char *) D_new_80071EF8,
};
s32 D_new_8005EB84 = 256;
s32 D_new_8005EB88 = 240;
s32 D_new_8005EB8C = 0; /* the movie */
u32 D_new_8005EB90 = 0; /* its frames decoded */
u32 D_new_8005EB94 = 0;
s32 D_new_8005EB98[2] = { 0 };

/* starts to read the controllers */
void func_new_80022120(NewState *state) {
    InitTAP((u8 *) &state->tap[0], sizeof(TapBuffer), (u8 *) &state->tap[1], sizeof(TapBuffer));
    StartTAP();
    state->tapSend[2][0] = 1;
    state->tapSend[2][1] = 0x73;
    state->tapSend[2][3] = 0;
    state->tapSend[2][2] = 0;
#if VERSION_EU
    state->tapSend[3][0] = 1;
    state->tapSend[3][1] = 0x73;
    state->tapSend[3][3] = 0;
    state->tapSend[3][2] = 0;
    SendTAP(state->tapSend[2], 7, state->tapSend[3], 7);
#else
#ifdef TARGET_PC
    state->tapSend[1][0] = 0; /* (the original never sets it, as eu does [3]: pad 2's motors by what the stack had) */
#endif
    SendTAP(state->tapSend[2], 7, state->tapSend[1], sizeof(TapBuffer));
#endif
}

void func_new_8002218C(void) {
    StopTAP();
}

/* port 1's buttons, 1: pressed */
u32 func_new_800221AC(NewState *state) {
    u32 low = 0xFFFF;
    u32 high = 0xFFFF;

    if (state->tap[0].status == 0xFF) {
        high = 0;
    } else {
        switch (state->tap[0].id >> 4) {
        case 4:
            low = state->tap[0].buttons;
#if VERSION_US
            if (!(low & PAD_CIRCLE)) {
                low &= ~PAD_CROSS & 0xFFFF;
            }
#endif
            break;
        case 7:
            low = state->tap[0].buttons;
            break;
        default:
            high = 0;
            break;
        }
    }
    high <<= 16;
    high |= low;
    return ~high;
}

/* plays a movie */
void func_new_80022224(s32 movie, s32 unused1, s32 unused2) {
    NewState *state = D_new_8005EB70;

#ifdef TARGET_PC
    if (port_intro_passed()) {
        return;
    }
#endif
    D_new_8005EB8C = movie;
    D_new_8005EB90 = 0;
    D_new_8005EB94 = 0;
    state->unk1DC = 0;
    state->unk1D8 = 0;
    func_new_80022AC4();
    if (func_new_800217EC(&state->file, D_new_8005EB74[movie]) != 0) {
        DecDCTReset(0);
        DecDCToutCallback(func_new_800226CC);
        func_new_80022688(state);
        func_new_80022350(0, state);
    }
    CdControlB(CdlPause, 0, 0);
    StUnSetRing();
    DecDCToutCallback(0);
    CdInit();
    CdSetDebug(0);
    VSync(0);
    SetDispMask(0);
}

void func_new_80022308(void) {
    RECT rect;

    rect.x = rect.y = 0;
    rect.w = 512;
    rect.h = 512;
    ClearImage(&rect, 0, 0, 0);
    DrawSync(0);
}

/* the movie's loop: each frame's run levels go to the MDEC while the one
   after is unpacked, its strips to the hidden picture as they come */
void func_new_80022350(s32 unused, NewState *state) {
    s32 misses = 0;
    s32 spin, ready, waiting;
    u32 pressed;

    VSync(0);
    SetDispMask(0);
    DrawSync(0);
    func_new_80022308();
    DrawSync(0);
    state->skipped = 0;
    state->atEnd = state->skipped;
    state->frame = 0;
    state->buffer = 0;
    StClearRing();
    CdControlB(CdlSeekL, (u8 *) &state->file.pos, 0);
    CdRead2(CdlModeStream | CdlModeSpeed | CdlModeRT | 8);
    state->haveFrame = func_new_80022824(state);
    while (1) {
        s32 playing = state->atEnd != 1 && state->skipped == 0;

        if (!playing) {
            break;
        }
        state->lastButtons = state->buttons;
        state->buttons = func_new_800221AC(state);
        pressed = state->buttons & ~state->lastButtons;
        if (D_new_8005EB94 > SKIP_AFTER && (pressed & (PAD_CROSS | PAD_START))) {
            state->skipped = 1;
        }
#ifdef TARGET_PC
        if (port_intro_passed()) {
            break;
        }
#endif
        if (D_new_8005EB8C == 3 && D_new_8005EB90 >= 288) {
            break;
        }
        ready = state->haveFrame && state->atEnd == 0;
        if (ready) {
            DecDCTin((u32 *) state->frames[state->frame], 1);
            D_new_8005EB90++;
        } else if (state->atEnd == 0 && ++misses == 10) {
            state->atEnd = 1;
            continue;
        }
        ready = state->haveFrame && state->atEnd == 0;
        if (ready) {
            state->frameDone = 0;
            state->strip = 0;
            DecDCTout((u32 *) state->strips[0], sizeof(MovieStrip) / 4);
        }
        if (state->atEnd == 0) {
            state->haveFrame = func_new_80022824(state);
        }
        spin = SPIN_LIMIT;
        do {
#ifdef TARGET_PC
            /* (the MDEC is done at once: only a frame that lacks some data) */
            if (state->frameDone == 0) {
                port_idle();
                spin = spin > SPINS_A_BLANK ? spin - SPINS_A_BLANK : 1;
            }
#endif
            waiting = --spin && state->frameDone == 0;
        } while (waiting);
        if (state->frameDone) {
            DrawSync(0);
            VSync(0);
            state->buffer ^= 1;
            PutDispEnv(&state->disp[state->buffer]);
            PutDrawEnv(&state->draw[state->buffer]);
            D_new_8005EB94++;
            SetDispMask(1);
        }
        if (state->atEnd == 2) {
            state->atEnd = 1;
        }
    }
    CdControlB(CdlPause, 0, 0);
    SetDispMask(0);
}

void func_new_80022688(NewState *state) {
    StSetRing(state->ring, MOVIE_RING_SECTORS);
    StSetStream(1, 1, 0xFFFFFFFF, 0, 0);
}

/* the MDEC has a strip out: loads it, asks for the next */
void func_new_800226CC(void) {
    NewState *state = D_new_8005EB70;

    if (StCdIntrFlag) {
        StCdInterrupt();
        StCdIntrFlag = 0;
    }
    state->stripRects[state->strip].x = state->strip * 24;
    state->stripRects[state->strip].y = state->buffer * D_new_8005EB88;
    LoadImage(&state->stripRects[state->strip], (u32 *) state->strips[state->strip]);
    if (++state->strip < MOVIE_STRIPS) {
        DecDCTout((u32 *) state->strips[state->strip], sizeof(MovieStrip) / 4);
    } else {
        state->frameDone = 1;
    }
}

/* unpacks the next frame's run levels; 0 when there is none */
s32 func_new_80022824(NewState *state) {
    u32 *data;
    u32 *header;
    s32 spin = SPIN_LIMIT;

    while (StGetNext(&data, &header) != 0) {
#ifdef TARGET_PC
        /* (a vertical blank has passed in StGetNext() if the drive reads) */
        spin = spin > GETS_A_BLANK ? spin - GETS_A_BLANK : 1;
#endif
        if (--spin == 0) {
            return 0;
        }
    }
    if (((u16 *) header)[STHEADER_WIDTH] == 16 || ((u16 *) header)[STHEADER_HEIGHT] == 16) {
        /* a 16-dot frame marks the end */
        CdControlB(CdlPause, 0, 0);
        state->atEnd = 2;
        StFreeRing(data);
        return 0;
    }
    state->frame ^= 1;
    DecDCTvlc(data, (u32 *) state->frames[state->frame]);
    StFreeRing(data);
    return 1;
}

/* sets up the pictures a movie plays in: 320 by 240, one above the other,
   at 24 bits */
void func_new_8002291C(s32 screenX, s32 screenY, NewState *state, s32 ntsc) {
    s32 i;
    s32 top = 26;

    if (ntsc) {
        D_new_8005EB84 = 240;
        top = 2;
    }
    for (i = 0; i < MOVIE_STRIPS; i++) {
        state->stripRects[i].x = 0;
        state->stripRects[i].y = 0;
        state->stripRects[i].w = 24;
        state->stripRects[i].h = 240;
    }
    for (i = 0; i < 2; i++) {
        SetDefDrawEnv(&state->draw[i], 0, i ? 240 : 0, 320, 240);
        SetDefDispEnv(&state->disp[i], 0, i ? 0 : 240, 320, 240);
        state->draw[i].r0 = 0;
        state->draw[i].g0 = 0;
        state->draw[i].b0 = 0;
        state->disp[i].screen.x = screenX;
        state->disp[i].screen.y = screenY + top;
        state->disp[i].screen.w = 256;
        state->disp[i].screen.h = 240;
        state->disp[i].isrgb24 = 1;
        state->draw[i].clip.x = 0;
        state->draw[i].clip.y = i * 240;
        state->draw[i].clip.w = 480;
        state->draw[i].clip.h = 240;
        state->stripRects[i].x = 0;
        state->stripRects[i].y = 0;
        state->stripRects[i].w = 24;
        state->stripRects[i].h = 240;
    }
    state->draw[0].ofs[1] = 0;
    state->draw[1].ofs[0] = 256;
}

/* the CD's sound: full, left to left and right to right */
void func_new_80022AC4(void) {
    CdlFILTER filter;
    SpuCommonAttr attr;
    CdlATV volume;

    filter.file = 1;
    filter.chan = 1;
    CdControlB(CdlSetfilter, (u8 *) &filter, 0);
    SpuInit();
    SpuStart();
    attr.mask = 0x2C3;
    attr.cd.volume.left = 0x7FFF;
    attr.cd.volume.right = 0x7FFF;
    attr.cd.mix = 1;
    attr.mvol.left = 0x3FFF;
    attr.mvol.right = 0x3FFF;
    SpuSetCommonAttr(&attr);
    volume.val0 = 128;
    volume.val1 = 0;
    volume.val2 = 128;
    volume.val3 = 0;
    CdMix(&volume);
}
