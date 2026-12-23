/* C20H25N3O: the stand-in for n2o (standin.h): a cube turned by the GTE,
   shaded, over the disc's second track played to its end, with a voice
   through the reverb, the controllers read by LIBTAP, and a file on the
   memory card. */
#include "../standin.h"
#include "psyq/gte.h"

static s32 runs;
s32 n2o_only = 1;
static DRAWENV draw[2];
static DISPENV disp[2];
static u8 pads[2][0x22];
static u8 motors[2][8];
static char heap[33 * 8];
static s32 track_ended;
static u8 block[64];  /* the voice's */
static u8 data[128];  /* the memory card's */

s32 printf(char *format, ...) {
    port_log("n2o: %s\n", format);
    return runs;
}

static s32 at_end(u32 desc) {
    if ((desc & 0xFF) == 3) {
        track_ended++;
    }
    return 0;
}

static void sound(void) {
    SpuCommonAttr common;
    SpuReverbAttr reverb;
    SpuVoiceAttr voice;
    u32 at;
    s32 i;

    _SpuInit(0);
    SpuInitMalloc(32, heap);
    SpuStart();
    reverb.mask = SPU_REV_MODE;
    reverb.mode = 3 | 0x100;
    SpuSetReverbModeParam(&reverb);
    SpuReserveReverbWorkArea(1);
    /* four ADPCM blocks, over and over */
    for (i = 0; i < 64; i++) {
        block[i] = (u8) (i % 16 >= 2 ? (i / 4 & 1 ? 0x44 : 0xCC) : i % 16 == 0 ? 0x05 : i == 1 ? 4 : i == 49 ? 3 : 2);
    }
    at = SpuMalloc(sizeof(block));
    SpuSetTransferMode(0);
    SpuSetTransferStartAddr(at);
    _spu_Fw(block, sizeof(block));
    SpuIsTransferCompleted(1);
    common.mask = SPU_COMMON_MVOLL | SPU_COMMON_MVOLR | SPU_COMMON_CDVOLL | SPU_COMMON_CDVOLR | SPU_COMMON_CDMIX;
    common.mvol.left = common.mvol.right = 0x3000;
    common.cd.volume.left = common.cd.volume.right = 0x4000;
    common.cd.mix = 1;
    SpuSetCommonAttr(&common);
    SpuSetReverb(1);
    SpuSetReverbModeDepth(0x3000, 0x3000);
    SpuSetReverbVoice(1, 1);
    voice.voice = 1;
    voice.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR | SPU_VOICE_PITCH | SPU_VOICE_WDSA | SPU_VOICE_ADSR_ADSR1 |
                 SPU_VOICE_ADSR_ADSR2;
    voice.volume.left = voice.volume.right = 0x1000;
    voice.pitch = 0x400;
    voice.addr = at;
    voice.adsr1 = 0x80FF;
    voice.adsr2 = 0x5FC8;
    SpuSetKeyOnWithAttr(&voice);
}

static void card(void) {
    s32 fd;
    s32 n = 0;

    InitCARD(1);
    StartCARD();
    _bu_init();
    _card_clear(0);
    fd = open("bu00:STANDIN", FREAD);
    if (fd < 0) {
        format("bu00:");
        fd = open("bu00:STANDIN", FCREAT | 1 << 16);
        printf("a new file");
    } else {
        read(fd, data, 128);
        n = data[0];
    }
    close(fd);
    data[0] = (u8) (n + 1);
    fd = open("bu00:STANDIN", FWRITE);
    if (fd < 0 || n + 1 < SHARED->rounds || write(fd, data, 128) != 128) {
        port_fatal("the memory card's file\n");
    }
    close(fd);
}

static const SVECTOR corners[8] = {
    { -60, -60, -60, 0 }, { 60, -60, -60, 0 }, { -60, 60, -60, 0 }, { 60, 60, -60, 0 },
    { -60, -60, 60, 0 },  { 60, -60, 60, 0 },  { -60, 60, 60, 0 },  { 60, 60, 60, 0 },
};
static const u8 faces[6][4] = { { 0, 1, 2, 3 }, { 5, 4, 7, 6 }, { 4, 0, 6, 2 }, { 1, 5, 3, 7 }, { 4, 5, 0, 1 }, { 2, 3, 6, 7 } };

s32 main(s32 argc, char **argv) {
    CdlLOC toc[100];
    u8 mode = CdlModeDA | CdlModeAP;
    OTTag ot[1];
    POLY_G4 poly[6];
    s32 i, k, n, event;

    if (runs != 0 || n2o_only != 1 || track_ended != 0 || pads[0][1] != 0) {
        port_fatal("n2o wasn't started afresh\n");
    }
    runs++;
    n2o_only = 7;
    ResetCallback();
    ResetGraph(0);
    SetVideoMode(VERSION_EU ? MODE_PAL : MODE_NTSC);
    InitGeom();
    SetGeomOffset(160, 120);
    SetGeomScreen(300);
    sound();
    card();
    InitTAP(pads[0], sizeof(pads[0]), pads[1], sizeof(pads[1]));
    SendTAP(motors[0], sizeof(motors[0]), motors[1], sizeof(motors[1]));
    StartTAP();
    CdInit();
    if (CdGetToc(toc) != 11) {
        port_fatal("the disc's tracks\n");
    }
    CdControlB(CdlSetmode, &mode, NULL);
    event = OpenEvent(0xF0000003, 0x40, EvMdINTR, (s32 (*)(void)) (void *) at_end);
    EnableEvent(event);
    CdControl(CdlPlay, (u8 *) &toc[2], NULL);
    for (i = 0; i < 2; i++) {
        SetDefDrawEnv(&draw[i], 0, i * 240, 320, 240);
        SetDefDispEnv(&disp[i], 0, (1 - i) * 240, 320, 240);
        draw[i].isbg = 1;
        draw[i].b0 = 60;
    }
    SetDispMask(1);
    for (i = 0; track_ended == 0 && i < 600; i++) {
        SVECTOR angle;
        MATRIX m;
        s32 sxy[8];

        angle.vx = (s16) (i * 24);
        angle.vy = (s16) (i * 40);
        angle.vz = (s16) ((pads[0][3] & 0x40) == 0 && pads[0][0] == 0 ? i * 16 : 0); /* (CROSS) */
        RotMatrixZYX_gte(&angle, &m);
        m.t[0] = m.t[1] = 0;
        m.t[2] = 420;
        gte_SetRotMatrix(&m);
        gte_SetTransMatrix(&m);
        for (k = 0; k < 8; k++) {
            gte_ldv0(&corners[k]);
            gte_rtps();
            gte_stsxy(&sxy[k]);
        }
        ClearOTag(ot, 1);
        for (k = 0; k < 6; k++) {
            POLY_G4 *p = &poly[k];

            SetPolyG4(p);
            setRGB0(p, 250, 40 * k, 0);
            setRGB1(p, 0, 250, 40 * k);
            setRGB2(p, 40 * k, 0, 250);
            setRGB3(p, 200, 200, 200);
            *(s32 *) &p->x0 = sxy[faces[k][0]];
            *(s32 *) &p->x1 = sxy[faces[k][1]];
            *(s32 *) &p->x2 = sxy[faces[k][2]];
            *(s32 *) &p->x3 = sxy[faces[k][3]];
            n = (p->x1 - p->x0) * (p->y2 - p->y0) - (p->x2 - p->x0) * (p->y1 - p->y0);
            if (n > 0) {
                AddPrim(ot, p);
            }
        }
        DrawSync(0);
        VSync(0);
        PutDispEnv(&disp[i & 1]);
        PutDrawEnv(&draw[i & 1]);
        DrawOTag(ot);
    }
    if (track_ended != 1) {
        port_fatal("the track ended %d times\n", track_ended);
    }
    CloseEvent(event);
    StopTAP();
    StopCARD();
    SpuQuit();
    SHARED->from_n2o += 100;
    return 2;
}
