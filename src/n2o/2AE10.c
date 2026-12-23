#include "common.h"
#include "game/timing.h"
#include "game/object.h"
#include "game/shared.h"
#include "game/sound.h"
#include "game/state.h"
#include "n2o/2AE10.h"
#include "n2o/34594.h"
#include "n2o/38494.h"
#include "n2o/656C.h"
#include "psyq/libapi.h"
#include "psyq/libc.h"
#include "psyq/libcd.h"
#include "psyq/libetc.h"
#include "psyq/libsnd.h"

Sound D_8007F928[SOUND_COUNT] = { { 0 } };

s32 D_8008F6B0 = 1; /* the sound's mode, as func_8002AED0 sets it: 0 stereo, 2 mono */
/* all voices, as func_8004BBE4 sets them */
SpuVoiceAttr D_8008F6B4 = {
    0xFFFFFF, 0xFF00, { 0x1FFF, 0x1FFF }, { 0, 0 }, { 0, 0 }, 0x400, 0, 0, 0, 0, 0, 1, 1, 3, 1, 1, 1, 12, 15, 0, 0,
};
SpuReverbAttr D_8008F6F4 = {
    SPU_REV_MODE | SPU_REV_DELAYTIME | SPU_REV_FEEDBACK, 8, { 0, 0 }, 42, 56,
};
s32 D_8008F708 = -1; /* the event for a track's end, -1: none */
/* what a sound's voice is set to */
SpuVoiceAttr D_8008F70C = {
    0, 0x93, { 0x1FFF, 0x1FFF }, { 0, 0 }, { 0, 0 }, 0x400, 0, 0, 0, 0, 0, 5, 5, 7, 1, 1, 1, 1, 15, 0, 0,
};
SpuVoiceAttr D_8008F74C = {
    0, 0x93, { 0x3FFF, 0x3FFF }, { 0, 0 }, { 0, 0 }, 0x400, 0, 0, 0, 0, 0, 5, 5, 7, 1, 1, 1, 1, 15, 0, 0,
};
s32 D_8008F78C = 0x3FFF; /* the loudest, by the setting */
/* sound 37's pitch by the kills in a row */
u16 D_8008F790[28] = {
    0x400, 0x464, 0x4CC, 0x530, 0x598, 0x5FC, 0x660, 0x6C4, 0x730, 0x794, 0x800, 0x8D8, 0x9A0, 0xA68,
    0xB30, 0xBF8, 0xCC0, 0xD88, 0xE50, 0xF18, 0x1000, 0x1190, 0x1320, 0x14B0, 0x1640, 0x17D0, 0x1960, 0x1AF0,
};
u32 D_8008F7C8 = 0; /* the last number of kills */
/* the ship's two voices, 18 and 19: all, and each one's pitch alone */
SpuVoiceAttr D_8008F7CC = {
    0x40000, 0x10090, { 1, 1 }, { 0, 0 }, { 0, 0 }, 0x400, 0, 0, 1, 0, 0, 5, 5, 7, 8, 1, 1, 1, 15, 0, 0,
};
SpuVoiceAttr D_8008F80C = {
    0x40000, SPU_VOICE_PITCH, { 0, 0 }, { 0, 0 }, { 0, 0 }, 0x400, 0, 0, 0, 0, 0, 5, 5, 7, 8, 1, 1, 1, 15, 0, 0,
};
SpuVoiceAttr D_8008F84C = {
    0x80000, SPU_VOICE_PITCH, { 0, 0 }, { 0, 0 }, { 0, 0 }, 0x400, 0, 0, 0, 0, 0, 5, 5, 7, 8, 1, 1, 1, 15, 0, 0,
};
s32 D_8008F88C[4] = { 1, 2, 0, 0 };
char D_8008F89C[] = "\\SYSTEM.CNF;1";
#if VERSION_EU
char D_8008F8AC[] = "\\SLES_008.09;1";
#else
char D_8008F8AC[] = "\\SLUS_006.37;1";
#endif
char D_8008F8BC[SPU_MALLOC_RECSIZ * (SOUND_BLOCKS + 1)] = { 0 };
SpuCommonAttr D_8008F914 = { 0 };
s32 D_8008F93C = 0;
u32 D_8008F940 = 0; /* where the sounds are in the SPU's memory */
s32 D_8008F944 = 0; /* how many */
u8 D_8008F948[24] = { 0 }; /* by voice: the sound it plays, 0xFE none */
SpuVoiceAttr D_8008F960 = { 0 };
u8 D_8008F9A0 = 0; /* the next voice to take */
ObjectSound D_8008F9A4[OBJECT_SOUNDS] = { { 0 } };
s16 D_8008F9E4 = 0;
s32 D_8008F9E8 = 0;
s32 D_8008F9EC = 0; /* where the track to play begins, a sector */
s32 D_8008F9F0 = 0;
s32 D_8008F9F4 = 0; /* where the CD plays from, 0: it doesn't */
s32 D_8008F9F8 = 0; /* 1: in any order */
s32 D_8008F9FC = 0; /* how many of D_8008FA00's are left */
u8 D_8008FA00[100] = { 0 }; /* the tracks in the order to play, the last first */
u32 D_8008FA64 = 0; /* the random numbers' seed, the music's own */
s32 D_8008FA68 = 0; /* 1: the track has ended */
s32 D_8008FA6C = 0; /* 1: all tracks, one after another: */
s32 D_8008FA70 = 0; /* the first, */
s32 D_8008FA74 = 0; /* the one that plays, */
s32 D_8008FA78 = 0; /* the last */
s32 D_8008FA7C = 0; /* the track that plays */
u32 D_8008FA80 = 0; /* the lid has been open: counts up once there is a disc */
u8 D_8008FA84 = 0; /* the next of D_8008F9A4 to take */
Settings D_8008FA88 = { { 0 } }; /* the settings while the game stands still */

static s32 D_800911CC; /* frames: every 32nd the disc is looked at */
static s32 D_800911D0; /* 1: the ship's two voices sound */

/* where the disc's tracks begin, if Shared is filled in */
void func_8004BB10(void) {
    Shared *shared = D_8008FF80;
    s32 count;
    u32 i;

    if (shared->size != sizeof(Shared)) {
        shared->filesValid = 0;
    }
    if (shared->filesValid) {
        count = CdGetToc(&shared->tracks.disc.end);
        if (count < 0) {
            count = 0;
        }
        shared->tracks.disc.count = count;
        for (i = 0; i < count; i++) {
            shared->tracks.disc.starts[i].sector = CdPosToInt(&shared->tracks.disc.starts[i].loc) + 10;
        }
        shared->tracks.disc.starts[count].sector = CdPosToInt(&shared->tracks.disc.end) + 10;
    }
}

/* starts the SPU */
void func_8004BBE4(void) {
    SpuInit();
    SpuStart();
    SpuInitMalloc(SOUND_BLOCKS, D_8008F8BC);
    SpuSetTransferMode(0);
    D_8008F914.mask |= SPU_COMMON_MVOLL | SPU_COMMON_MVOLR;
    D_8008F914.mvol.left = 0x3FFF;
    D_8008F914.mvol.right = 0x3FFF;
    SpuSetCommonAttr(&D_8008F914);
    SpuSetVoiceAttr(&D_8008F6B4);
    if (SpuSetReverbModeParam(&D_8008F6F4) != -1) {
        SpuReserveReverbWorkArea(1);
        SpuClearReverbWorkArea(7);
    }
}

/* ends it, before the next program */
void func_8004BC88(void) {
    SpuReserveReverbWorkArea(0);
    SpuClearReverbWorkArea(7);
    if (D_8008F708 != -1) {
        DisableEvent(D_8008F708);
        D_8008F708 = -1;
        CloseEvent(D_8008F708);
    }
    SpuQuit();
}

/* the sounds to the SPU's memory; 0: there is no room */
s32 func_8004BCE4(SoundFileEntry *entry) {
    Sound *sounds = D_8007F928;
    s32 addr = 0;
    s32 total = 0;
    u16 n = 0;
    s32 count = entry->offset >> 3;
    s32 i;
    s32 wait;
    s32 start;

    if (count > SOUND_COUNT) {
        count = SOUND_COUNT;
    }
    D_8008F944 = count;
    for (i = 0; i < count; i++) {
        sounds[i].pitch = 0x400;
        sounds[i].addr = addr;
        sounds[i].voice = 0xFF;
        sounds[i].lastVoice = 0xFF;
        n++;
        if (n >= 8) {
            n = 0;
        }
        total += entry->size;
        addr += entry->size;
        entry++;
    }
    for (; i < SOUND_COUNT; i++) {
        sounds[i].pitch = 0x400;
        sounds[i].addr = 0;
        sounds[i].voice = 0xFF;
        sounds[i].lastVoice = 0xFF;
    }
    start = SpuMalloc(total + 15);
    D_8008F940 = start;
    if (start < 0x100F) {
        return 0;
    }
    addr = (start + 15) & ~15;
    for (i = 0; i < count; i++) {
        sounds[i].addr += addr;
    }
    wait = 400;
    sounds[9].pitch = 0x800;
    sounds[11].pitch = 0x800;
    sounds[15].pitch = 0x800;
    sounds[38].pitch = 0x200;
    sounds[14].pitch = 0x5F4;
    sounds[52].addr = sounds[10].addr;
    sounds[52].pitch = 0x658;
    sounds[69].addr = sounds[0].addr;
    sounds[69].pitch = 0x320;
    sounds[68].addr = sounds[16].addr;
    sounds[68].pitch = 0x708;
    sounds[70].addr = sounds[31].addr;
    sounds[70].pitch = 0x800;
    sounds[66].addr = sounds[3].addr;
    sounds[66].pitch = 0x800;
    sounds[67].addr = sounds[4].addr;
    sounds[67].pitch = 0x800;
    sounds[53].addr = sounds[10].addr;
    sounds[53].pitch = 0x800;
    sounds[54].addr = sounds[0].addr;
    sounds[54].pitch = 0x270;
    sounds[55].addr = sounds[18].addr;
    sounds[55].pitch = 0x658;
    sounds[23].pitch = 0x658;
    sounds[31].pitch = 0x590;
    sounds[56].addr = sounds[40].addr;
    sounds[36].pitch = 0x400;
    sounds[38].pitch = 0x39C;
    sounds[56].pitch = 0x800;
    sounds[57].addr = sounds[35].addr;
    sounds[57].pitch = 0x800;
    sounds[58].addr = sounds[33].addr;
    sounds[58].pitch = 0x800;
    sounds[59].addr = sounds[33].addr;
    sounds[59].pitch = 0xED8;
    sounds[64].addr = sounds[33].addr;
    sounds[64].pitch = 0x320;
    sounds[60].addr = sounds[41].addr;
    sounds[60].pitch = 0x1000;
    sounds[61].addr = sounds[35].addr;
    sounds[61].pitch = 0x800;
    sounds[62].addr = sounds[22].addr;
    sounds[62].pitch = 0x200;
    sounds[63].addr = sounds[11].addr;
    sounds[63].pitch = 0x400;
    sounds[65].addr = sounds[8].addr;
    sounds[65].pitch = 0x2BC;
    SpuSetTransferStartAddr(addr);
    SpuWrite((u8 *) entry, total);
    do {
        if (SpuIsTransferCompleted(0)) {
            break;
        }
        VSync(0);
    } while (--wait != 0);
    SpuSetReverb(1);
    SpuSetReverbModeDepth(0x4FFF, 0x4FFF);
    SpuSetReverbVoice(0, 0xFFFFFF);
    return 1;
}

/* the voice for a sound, and the one it had, a bit each: 1 when it is the one
   it had before, and its address still set; else the next of 16 */
s16 func_8004BFD4(u16 *bit, u16 *oldBit, s32 sound) {
    u8 next = D_8007F928[sound].voice;
    u8 voice = D_8007F928[sound].lastVoice;

    if (next == 0xFF) {
        *oldBit = 0;
    } else if (D_8008F948[next] != (sound & 0xFF)) {
        next = 0xFF;
        *oldBit = 0;
    } else {
        *oldBit = 1 << next;
    }
    D_8007F928[sound].lastVoice = next;
    if (voice != 0xFF && D_8008F948[voice] == (sound & 0xFF)) {
        D_8007F928[sound].voice = voice;
        *bit = 1 << voice;
        return 1;
    }
    voice = D_8008F9A0;
    next = voice + 1;
    if (next >= 16) {
        next = 0;
    }
    D_8008F9A0 = next;
    if (1 << voice == *oldBit) {
        voice = next;
        next = voice + 1;
        if (next >= 16) {
            next = 0;
        }
        D_8008F9A0 = next;
    }
    D_8007F928[sound].voice = voice;
    D_8008F948[voice] = sound;
    *bit = 1 << voice;
    return 0;
}

/* plays a sound: at the loudest; */
void func_8004C110(s32 sound) {
    u16 bit;
    u16 oldBit;
    s32 addr;

    func_8004BFD4(&bit, &oldBit, sound);
    SpuSetKey(0, oldBit | bit);
    SpuSetReverbVoice(0, bit);
    addr = D_8007F928[sound].addr;
    D_8008F70C.volume.left = D_8008F78C;
    D_8008F70C.volume.right = D_8008F78C;
    D_8008F70C.voice = bit;
    D_8008F70C.addr = addr;
    D_8008F70C.pitch = D_8007F928[sound].pitch;
    SpuSetVoiceAttr(&D_8008F70C);
    SpuSetKey(1, bit);
}

/* with a volume for each side (flags: 1 with reverb, 2 the right side turned
   round); */
void func_8004C1B8(s32 sound, s32 flags, s32 left, s32 right) {
    u16 bit;
    u16 oldBit;
    s32 addr;
    s32 volume = D_8008E884.values[SETTING_SFX];
    s32 mode;

    func_8004BFD4(&bit, &oldBit, sound);
    left = left * volume >> 5;
    right = right * volume >> 5;
    mode = D_8008F6B0;
    if (mode == 2) {
        right = (left + right) >> 1;
        left = right;
    }
    SpuSetKey(0, oldBit | bit);
    if (flags & 1) {
        SpuSetReverbVoice(1, bit);
    } else {
        SpuSetReverbVoice(0, bit);
    }
    addr = D_8007F928[sound].addr;
    D_8008F70C.volume.left = left;
    D_8008F70C.voice = bit;
    D_8008F70C.addr = addr;
    D_8008F70C.pitch = D_8007F928[sound].pitch;
    if ((flags & 2) && mode == 0) {
        D_8008F70C.volume.right = -right;
    } else {
        D_8008F70C.volume.right = right;
    }
    SpuSetVoiceAttr(&D_8008F70C);
    SpuSetKey(1, bit);
}

/* all round: the right side turned round, or reverb where that does nothing; */
void func_8004C308(s32 sound, s32 volume) {
    u16 bit;
    u16 oldBit;
    s32 addr;

    func_8004BFD4(&bit, &oldBit, sound);
    SpuSetKey(0, oldBit | bit);
    SpuSetReverbVoice(0, bit);
    addr = D_8007F928[sound].addr;
    D_8008F70C.volume.left = volume;
    D_8008F70C.voice = bit;
    D_8008F70C.addr = addr;
    if (D_8008F6B0) {
        SpuSetReverbVoice(1, bit);
        D_8008F70C.volume.right = volume;
    } else {
        D_8008F70C.volume.right = -volume;
    }
    D_8008F70C.pitch = D_8007F928[sound].pitch;
    SpuSetVoiceAttr(&D_8008F70C);
    SpuSetKey(1, bit);
}

void func_8004C3DC(s32 sound) {
    func_8004C308(sound, D_8008F78C);
}

void func_8004C400(s32 sound) {
    func_8004C308(sound, (u32) D_8008F78C >> 1);
}

/* with reverb; */
void func_8004C424(s32 sound, s32 volume) {
    u16 bit;
    u16 oldBit;
    s32 addr;

    func_8004BFD4(&bit, &oldBit, sound);
    SpuSetKey(0, oldBit | bit);
    SpuSetReverbVoice(0, bit);
    addr = D_8007F928[sound].addr;
    D_8008F70C.volume.left = volume;
    D_8008F70C.volume.right = volume;
    D_8008F70C.voice = bit;
    D_8008F70C.addr = addr;
    D_8008F70C.pitch = D_8007F928[sound].pitch;
    SpuSetVoiceAttr(&D_8008F70C);
    SpuSetReverbVoice(1, bit);
    SpuSetKey(1, bit);
}

void func_8004C4E0(s32 sound) {
    func_8004C424(sound, (u32) D_8008F78C >> 1);
}

void func_8004C504(s32 sound) {
    func_8004C424(sound, D_8008F78C);
}

/* sound 61 again and again, lower each time */
void func_8004C528(GameState *state, u32 pitch) {
    s32 wait;

    if (pitch) {
        wait = state->unk384 - 1;
        if (wait == 0) {
            pitch -= 0x80;
            if (pitch >= 0x270) {
                state->unk386 = pitch;
                D_8007F928[61].pitch = pitch;
                func_8004C504(61);
            } else {
                state->unk386 = 0;
            }
            wait = BY_VERSION(12, 10);
        }
        state->unk384 = wait;
    }
}

/* sound 37, higher with each kill in a row */
void func_8004C594(GameState *state, u32 kills) {
    u32 before = D_8008F7C8;

    if (kills >= 3 || before >= 3) {
        D_8008F7C8 = kills;
        if (kills >= 28) {
            kills = 27;
        }
        D_8007F928[37].pitch = D_8008F790[kills];
        func_8004C504(37);
    }
}

/* on a voice of its own */
void func_8004C5F8(s32 sound, s32 voice) {
    Sound *entry = &D_8007F928[sound];
    s32 bit = 1 << voice;
    s32 addr;
    s32 volume;
    s16 left;

    SpuSetKey(0, bit);
    SpuSetReverbVoice(1, bit);
    addr = entry->addr;
    volume = D_8008F78C;
    left = volume;
    D_8008F74C.voice = bit;
    D_8008F74C.volume.left = left;
    D_8008F74C.addr = addr;
    D_8008F74C.pitch = entry->pitch;
    if (D_8008F6B0) {
        D_8008F74C.volume.right = left;
    } else {
        D_8008F74C.volume.right = -volume;
    }
    SpuSetVoiceAttr(&D_8008F74C);
    SpuSetKey(1, bit);
}

/* as loud as it is near, in the middle; sound | 0x200: half as loud */
void func_8004C6AC(GameState *state, s32 sound, s32 position) {
    u16 bit;
    u16 oldBit;
    Sound *from;
    s32 addr;
    u16 pitch;
    s32 volume;

    if (state->splitScreen) {
        s32 position2 = position;
        s32 behind = state->unk1CC;
        s32 length = state->tunnelLength;

        position = position2 - state->cameraPosition;
        if (position < behind) {
            position += length;
        }
        position2 -= state->cameraPosition2;
        if (position2 < behind) {
            position2 += length;
        }
        if (position2 < position) {
            position = position2;
        }
    } else {
        position = position - state->cameraPosition;
        if (position < state->unk1CC) {
            position += state->tunnelLength;
        }
    }
    volume = 0x3830 - position;
    if (volume >= 0x4000) {
        volume = 0x3FFF;
    }
    if (volume >= 0) {
        if (sound & 0x200) {
            sound -= 0x200;
            volume >>= 1;
        }
        if (func_8004BFD4(&bit, &oldBit, sound)) {
            SpuSetKey(0, oldBit | bit);
            if (volume < 7000 || volume > 10000) {
                SpuSetReverbVoice(1, bit);
            } else {
                SpuSetReverbVoice(0, bit);
            }
            D_8008F960.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
            D_8008F960.voice = bit;
            volume = volume * D_8008E884.values[SETTING_SFX] >> 5;
            D_8008F960.volume.left = volume;
            D_8008F960.volume.right = volume;
            SpuSetVoiceAttr(&D_8008F960);
        } else {
            SpuSetKey(0, oldBit | bit);
            if (volume < 7000 || volume > 10000) {
                SpuSetReverbVoice(1, bit);
            } else {
                SpuSetReverbVoice(0, bit);
            }
            D_8008F960.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR | SPU_VOICE_PITCH | SPU_VOICE_WDSA;
            from = &D_8007F928[sound];
            addr = from->addr;
            pitch = from->pitch;
            D_8008F960.addr = addr;
            D_8008F960.pitch = pitch;
            volume = volume * D_8008E884.values[SETTING_SFX] >> 5;
            D_8008F960.volume.left = volume;
            D_8008F960.voice = bit;
            D_8008F960.volume.right = volume;
            SpuSetVoiceAttr(&D_8008F960);
        }
        SpuSetKey(1, bit);
    }
}

/* the CD's sound into the SPU's, the right side turned round for the surround
   mode */
void func_8004C8B4(void) {
    D_8008F914.mask |= SPU_COMMON_CDVOLL | SPU_COMMON_CDVOLR | SPU_COMMON_CDMIX;
    D_8008F914.cd.volume.left = 0x7FFF;
    D_8008F914.cd.volume.right = 0x7FFF;
    D_8008F914.cd.mix = 1;
    if (D_8008E884.values[SETTING_MODE] == 3) {
        D_8008F914.cd.volume.right = -0x7FFF;
    }
    SpuSetCommonAttr(&D_8008F914);
}

/* no sound has a voice, and the volume as it is set */
void func_8004C914(void) {
    s32 count = D_8008F944;
    s32 i;

    for (i = 0; i < count; i++) {
        D_8007F928[i].voice = 0xFF;
        D_8007F928[i].lastVoice = 0xFF;
    }
    memset(D_8008F948, 0xFE, 16);
    D_8008F78C = D_8008E884.values[SETTING_SFX] * 0x3FFF >> 5;
    func_8004C8B4();
}

void func_8004C9A0(CdlATV *volume) {
    func_8004C8B4();
    CdMix(volume);
}

/* a random number below n */
u32 func_8004C9D0(u32 n) {
    u32 number;

    number = D_8008FA64;
    number = number * 0x5E5 + 0x29;
    number &= 0xFFFF;
    D_8008FA64 = number;
    number *= n;
    return number >> 16;
}

/* the disc's tracks in a new order; returns how many */
s32 func_8004CA0C(void) {
    s32 count = D_8008FF80->tracks.disc.count;
    s32 track = 2;
    u8 *tracks;
    s32 i;

    if (D_800903BC) {
        track = 3;
        count--;
    }
    if (count <= 0) {
        count = 1;
        track = 0;
    }
    D_8008FA00[0] = 0;
    tracks = D_8008FA00;
    for (i = 0; i < count; i++) {
        tracks[i] = track++;
    }
    if (count >= 2) {
        for (i = 0; i < count; i++) {
            s32 a = func_8004C9D0(count);
            s32 b = func_8004C9D0(count);

            if (a != b) {
                u8 swap = tracks[a];

                tracks[a] = tracks[b];
                tracks[b] = swap;
            }
        }
    }
    D_8008F9FC = count;
    return count;
}

/* the next of them */
s32 func_8004CB04(void) {
    s32 left = D_8008F9FC;

    if (left != 0 || (left = func_8004CA0C()) != 0) {
        left--;
        D_8008F9FC = left;
        return D_8008FA00[left];
    }
    return 0;
}

/* the CD's event: the track has ended */
s32 func_8004CB54(u32 event) {
    if ((event & 0xFF) == 3) {
        D_8008FA68 = 1;
    }
    return 0;
}

s32 func_8004CB74(s32 command, s32 sector) {
    CdlLOC loc;

    if (D_8008F708 != -1) {
        DisableEvent(D_8008F708);
        CloseEvent(D_8008F708);
    }
    D_8008FA68 = 0;
    CdIntToPos(sector, &loc);
    if (CdControl(command, (u8 *) &loc, 0) == 1) {
        D_8008F9F4 = D_8008F9EC;
    }
    D_8008F708 = OpenEvent(HwCdRom, EvSpDE, EvMdINTR, (s32 (*)(void)) func_8004CB54);
    if (D_8008F708 != -1) {
        EnableEvent(D_8008F708);
    }
    return 0;
}

/* once a frame: another disc in the drive, the next track */
void func_8004CC34(GameState *state) {
    CdlFILE file;
    s32 status;
    s32 track;
    Shared *shared;

    if ((++D_800911CC & 0x1F) == 0) {
        status = CdDiskReady(1);
        if (status == CdlStatShellOpen) {
            D_8008F9F4 = 0;
            D_800903BC = 0;
            D_8008FA80 = 1;
        }
        if (D_8008FA80) {
            if (status == CdlComplete) {
                if (state->gameState == STATE_PLAY && !(state->flags & BY_VERSION(0x2DB, 0x6DB))) {
                    D_8008F9F4 = 0;
                    func_8004DE38(state);
                    state->unk31A = 8;
                }
                D_800911CC = 0x1F;
                if (++D_8008FA80 >= 5) {
                    if (CdSearchFile(&file, D_8008F89C) == NULL) {
                        D_800903BC = 0;
                    } else {
                        D_800903BC = 1;
                        if (CdSearchFile(&file, D_8008F8AC) == NULL) {
                            D_800903BC = 2;
                        }
                    }
                    func_8004BB10();
                    if (D_8008FF80->tracks.disc.count) {
                        if (!(state->flags & 1)) {
                            func_8004CEDC(D_8008E884.values[SETTING_TRACK], 0);
                        } else {
                            func_8004CEDC(D_8008E884.values[SETTING_TRACK], 1);
                        }
                    }
                    D_8008FA80 = 0;
                }
            } else {
                D_800911CC = 0x1F;
            }
        }
    }
    if (D_8008F9F4 && !(state->flags & 1) && D_8008FA68) {
        if (D_8008FA6C) {
            track = D_8008FA74 + 1;
            if (D_8008FA78 < track) {
                track = D_8008FA70;
            }
            shared = D_8008FF80;
            D_8008FA74 = track;
            D_8008FA7C = track;
            D_8008F9EC = shared->tracks.bySetting[track].sector;
        } else if (D_8008F9F8) {
            s32 next;

            shared = D_8008FF80;
            next = func_8004CB04();
            D_8008FA7C = next;
            D_8008F9EC = shared->tracks.bySetting[next].sector;
        }
        func_8004CB74(CdlPlay, D_8008F9EC);
    }
}

/* plays from a sector on */
void func_8004CE84(s32 sector) {
    u8 mode[4];

    mode[0] = CdlModeDA | CdlModeAP;
    CdControlB(CdlSetmode, mode, 0);
    VSync(0);
    VSync(3);
    func_8004CB74(CdlPlay, sector);
}

/* the setting "track": 0 all, 1 in any order, the others one; stopped: it
   plays when the game goes on */
void func_8004CEDC(s32 track, s32 stopped) {
    Shared *shared = D_8008FF80;
    s32 first;
    s32 last;

    D_8008F9F4 = 0;
    if (track < 0) {
        return;
    }
    first = 1;
    if (track == 1) {
        D_8008F9F8 = 1;
        func_8004CA0C();
        track = func_8004CB04();
        if (track == 0) {
            return;
        }
    } else {
        D_8008F9F8 = 0;
    }
    last = shared->tracks.disc.count + 1;
    if (last < track) {
        track = last;
        if (first && track == 1) {
            return;
        }
    }
    if (track == 0) {
        D_8008FA6C = 1;
        first++;
        if (D_800903BC) {
            first++;
        }
        D_8008FA70 = first;
        D_8008FA74 = first;
        D_8008FA7C = first;
        D_8008FA78 = shared->tracks.disc.count + 1;
        D_8008F9EC = shared->tracks.bySetting[first].sector;
    } else {
        D_8008FA6C = 0;
        D_8008FA7C = track;
        D_8008F9EC = shared->tracks.bySetting[track].sector;
    }
    if (stopped) {
        D_8008F9F4 = D_8008F9EC;
    } else {
        func_8004CE84(D_8008F9EC);
    }
}

void func_8004D010(void) {
    if (D_8008F9F4) {
        func_8004CE84(D_8008F9F4);
    }
}

/* stops the CD and keeps where it was */
void func_8004D038(void) {
    u8 result[8];
    CdlLOC loc;
    u8 mode[4];

    if (D_8008F9F4) {
        if (CdControlB(CdlGetlocP, 0, result)) {
            loc.minute = result[5];
            loc.second = result[6];
            loc.sector = 0;
            D_8008F9F4 = CdPosToInt(&loc);
        }
        mode[0] = 0;
        CdControl(CdlPause, 0, 0);
        CdControlB(CdlSetmode, mode, 0);
    }
}

void func_8004D0B0(void) {
    func_8004D038();
}

void func_8004D0D0(void) {
    u8 result[8];

    if (D_8008F9F4) {
        CdSync(0, result);
        func_8004CE84(D_8008F9F4);
        if (D_8008FF80->tracks.disc.count < D_8008FA7C) {
            D_8008FA68 = 1;
        }
    }
}

/* the music, as it is set */
void func_8004D12C(void) {
    CdlATV mix;
    u32 volume = D_8008E884.values[SETTING_MUSIC] * 2108 / 256;

    if (volume > 255) {
        volume = 255;
    }
    mix.val0 = volume;
    mix.val1 = 0;
    mix.val2 = volume;
    mix.val3 = 0;
    if (D_8008F6B0 == 2) {
#if VERSION_EU
        volume >>= 1;
        mix.val0 = volume;
        mix.val1 = volume;
        mix.val2 = volume;
        mix.val3 = volume;
#else
        mix.val1 = volume;
        mix.val3 = volume;
#endif
    }
    func_8004C9A0(&mix);
    func_8004C8B4();
#if VERSION_EU
}

/* and the track */
void func_8004DB8C_eu(void) {
    func_8004D12C();
#endif
    func_8004CEDC(D_8008E884.values[SETTING_TRACK], 0);
}

/* the ship's two sounds that never end, voices 18 and 19 */
void func_8004D1C0(s32 on) {
    s32 voice;
    s32 addr;

    if (on == 0) {
        D_800911D0 = 0;
        D_8008F9E4 = 20;
        SpuSetKey(0, 0xC0000);
    } else {
        voice = 0x40000;
        addr = D_8007F928[51].addr;
        D_800911D0 = 1;
        SpuSetKey(0, 0xC0000);
        D_8008F7CC.voice = voice;
        D_8008F7CC.mask = 0x10093;
        D_8008F7CC.addr = addr;
        D_8008F7CC.loop_addr = addr;
        SpuSetVoiceAttr(&D_8008F7CC);
        voice = 0x80000;
        addr = D_8007F928[51].addr;
        D_8008F7CC.mask = 0x10093;
        D_8008F7CC.voice = voice;
        D_8008F7CC.addr = addr;
        D_8008F7CC.loop_addr = addr;
        SpuSetVoiceAttr(&D_8008F7CC);
        SpuSetKey(1, 0xC0000);
        SpuSetReverbVoice(1, 0x80000);
    }
}

void func_8004D2A8(void) {
    func_8004C914();
    memset(D_8008F9A4, 0, sizeof(D_8008F9A4));
    func_8004D1C0(0);
    func_8004D1C0(1);
}

/* the object is gone: its sound stays where it is */
void func_8004D2EC(Object *object) {
    ObjectSound *entry = D_8008F9A4;
    s32 i;

    for (i = 0; i < OBJECT_SOUNDS; i++) {
        if (object == entry->object) {
            entry->object = NULL;
            return;
        }
        entry++;
    }
}

/* a free element, or the next in turn */
ObjectSound *func_8004D328(void) {
    ObjectSound *entry = D_8008F9A4;
    s32 i;

    for (i = 0; i < OBJECT_SOUNDS; i++) {
        if (entry->object == NULL) {
            return entry;
        }
        entry++;
    }
    entry = &D_8008F9A4[D_8008FA84];
    i = D_8008FA84 + 1;
    if (i >= OBJECT_SOUNDS) {
        i = 0;
    }
    D_8008FA84 = i;
    return entry;
}

/* once a frame: the sounds that follow objects, and the ship's own two: 18 its
   speed, 19 how it turns */
void func_8004D384(GameState *state) {
    ObjectSound *entry;
    u32 i;
    s32 mode;
    s32 side;
    s32 other;
    s32 volume;
    s32 ambient;
    s32 turn;
    s32 voice;
    s32 now;
    s32 last;

    func_8004CC34(state);
    entry = D_8008F9A4;
    mode = D_8008F6B0;
    for (i = 0; i < OBJECT_SOUNDS; i++) {
        Object *object = entry->object;

        if (object != NULL) {
            if ((object->flags & OBJECT_USED) && (voice = entry->voice) == D_8007F928[entry->sound].voice) {
                other = entry->volume;
                side = state->screenWidth / 2 - object->screenX;
                if (side > 0) {
                    if (side > 192) {
                        side = 192;
                    }
                    side = 255 - side;
                    side = side * other >> 8;
                    if (side >= 0x3FFF) {
                        side = 0x3FFF;
                    }
                    if (mode == 2) {
                        side = (other + side) >> 1;
                        other = side;
                    }
                    SpuSetVoiceVolume(voice, other, side);
                } else {
                    side = -side;
                    if (side > 192) {
                        side = 192;
                    }
                    side = 255 - side;
                    side = side * other >> 8;
                    if (side >= 0x3FFF) {
                        side = 0x3FFF;
                    }
                    if (mode == 2) {
                        side = (other + side) >> 1;
                        other = side;
                    }
                    SpuSetVoiceVolume(voice, side, other);
                }
            } else {
                entry->object = NULL;
            }
        }
        entry++;
    }
    if (D_800911D0) {
        ambient = D_8008E884.values[SETTING_AMBIENT];
        turn = state->players[0].speed * 512 / BY_VERSION(70, 85);
        turn += 0x100;
        if (turn < 0) {
            turn = 0;
        }
        if (turn != D_8008F80C.pitch) {
            D_8008F80C.pitch = turn;
            SpuSetVoiceAttr(&D_8008F80C);
        }
        volume = state->players[0].brakeLag * 2 + 0x2000;
        if (volume >= 0x4000) {
            volume = 0x3FFF;
        }
        side = state->screenWidth / 2 - state->objects[0].screenX;
        if (side > 0) {
            if (side > 192) {
                side = 192;
            }
            side = 255 - side;
            side = side * volume >> 8;
            if (side >= volume) {
                side = volume;
            }
            other = volume * ambient >> 4;
            side = side * ambient >> 5;
            if (mode == 2) {
                side = (other + side) >> 1;
                other = side;
            }
            SpuSetVoiceVolume(18, other, side);
        } else {
            side = -side;
            if (side > 192) {
                side = 192;
            }
            side = 255 - side;
            side = side * volume >> 8;
            if (side >= volume) {
                side = volume;
            }
            other = volume * ambient >> 4;
            side = side * ambient >> 5;
            if (mode == 2) {
                side = (other + side) >> 1;
                other = side;
            }
            SpuSetVoiceVolume(18, side, other);
        }
        side = state->viewTurns[0].y;
        turn = state->viewTurns[0].x;
        if (side < 0) {
            side = -side;
        }
        if (turn < 0) {
            turn = 0;
        }
        side += turn;
        turn = side;
        SpuSetVoiceVolume(19, turn * ambient * 2, turn * ambient * 2);
        now = turn * 16;
        last = D_8008F84C.pitch - 0x384;
        turn = now - last;
        turn >>= 3;
        if (turn != 0) {
            D_8008F84C.pitch += turn;
            SpuSetVoiceAttr(&D_8008F84C);
        }
    }
}

/* a sound that follows an object: as loud as it is near, louder on the side
   where it is */
void func_8004D72C(GameState *state, s32 sound, Object *object) {
    u16 bit;
    u16 oldBit;
    Sound *from;
    SpuVoiceAttr *attr;
    s32 addr;
    u16 pitch;
    ObjectSound *entry;
    s32 volume;
    s32 distance;
    s32 most;
    s32 side;
    s32 left;
    s32 right;
    s32 mode;
    s32 known;

    if (state->splitScreen) {
        s32 distance2 = object->position;
        s32 behind = state->unk1CC;
        s32 length = state->tunnelLength;

        distance = distance2 - state->cameraPosition;
        if (distance < behind) {
            distance += length;
        }
        distance2 -= state->cameraPosition2;
        if (distance2 < behind) {
            distance2 += length;
        }
        if (distance2 < distance) {
            distance = distance2;
        }
    } else {
        distance = object->position - state->cameraPosition;
        if (distance < state->unk1CC) {
            distance += state->tunnelLength;
        }
    }
    volume = 0x3830 - distance;
    if (volume >= 0x4000) {
        volume = 0x3FFF;
    }
    if (volume > 0) {
        if (sound & 0x200) {
            sound -= 0x200;
            volume >>= 1;
        }
        most = D_8008F78C;
        volume = volume * D_8008E884.values[SETTING_SFX] >> 5;
        entry = func_8004D328();
        side = state->screenWidth / 2 - object->screenX;
        if (side > 0) {
            if (side > 192) {
                side = 192;
            }
            side = 255 - side;
            right = side * volume >> 8;
            left = volume;
            if (right >= most) {
                right = most;
            }
        } else {
            side = -side;
            if (side > 192) {
                side = 192;
            }
            side = 255 - side;
            left = side * volume >> 8;
            right = volume;
            if (left >= most) {
                left = most;
            }
        }
        known = func_8004BFD4(&bit, &oldBit, sound);
        if (entry != NULL) {
            entry->object = object;
            entry->volume = volume;
            entry->sound = sound;
            entry->voice = D_8007F928[sound].voice;
        }
        SpuSetKey(0, oldBit | bit);
        mode = D_8008F6B0;
        if (volume < 7000 || volume > 10000) {
            SpuSetReverbVoice(1, bit);
        } else {
            SpuSetReverbVoice(0, bit);
        }
        if (mode == 2) {
            right = (left + right) >> 1;
            left = right;
        }
        attr = &D_8008F960;
        attr->volume.left = left;
        attr->volume.right = right;
        attr->voice = bit;
        if (known) {
            attr->mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
            SpuSetKeyOnWithAttr(attr);
        } else {
            attr->mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR | SPU_VOICE_PITCH | SPU_VOICE_WDSA;
            from = &D_8007F928[sound];
            addr = from->addr;
            pitch = from->pitch;
            attr->addr = addr;
            attr->pitch = pitch;
            SpuSetKeyOnWithAttr(attr);
        }
    }
}

/* louder on an object's side, however far it is */
#ifdef NON_MATCHING
/* 1 differing word (us 1, eu 1): the second multiplication takes the volume
   from the other of the two registers that hold it */
void func_8004D9D0(GameState *state, s32 sound, Object *object) {
    u16 bit;
    u16 oldBit;
    Sound *from;
    SpuVoiceAttr *attr;
    s32 addr;
    u16 pitch;
    s32 most = D_8008F78C;
    s32 volume = D_8008E884.values[SETTING_SFX] * 0x210;
    s32 side = state->screenWidth / 2 - object->screenX;
    s32 left;
    s32 right;
    s32 mode;
    s32 known;

    if (side > 0) {
        if (side > 192) {
            side = 192;
        }
        side = 255 - side;
        right = side * volume >> 8;
        left = volume;
        if (right >= most) {
            right = most;
        }
    } else {
        side = -side;
        if (side > 192) {
            side = 192;
        }
        side = 255 - side;
        left = side * volume >> 8;
        right = volume;
        if (left >= most) {
            left = most;
        }
    }
    known = func_8004BFD4(&bit, &oldBit, sound);
    mode = D_8008F6B0;
    SpuSetKey(0, oldBit | bit);
    SpuSetReverbVoice(1, bit);
    if (mode == 2) {
        right = (left + right) >> 1;
        left = right;
    }
    attr = &D_8008F960;
    attr->volume.left = left;
    attr->volume.right = right;
    attr->voice = bit;
    if (known) {
        attr->mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
        SpuSetKeyOnWithAttr(attr);
    } else {
        attr->mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR | SPU_VOICE_PITCH | SPU_VOICE_WDSA;
        from = &D_8007F928[sound];
        addr = from->addr;
        pitch = from->pitch;
        attr->addr = addr;
        attr->pitch = pitch;
        SpuSetKeyOnWithAttr(attr);
    }
}
#else
INCLUDE_ASM("asm/n2o/nonmatchings/2AE10", func_8004D9D0);
#endif

/* by distance and side, once (flags: 1 loud enough to hear at any distance, 2
   the right side turned round) */
void func_8004DB58(GameState *state, s32 sound, Object *object, s32 flags) {
    u16 bit;
    u16 oldBit;
    Sound *from;
    SpuVolume *sides;
    s32 addr;
    u16 pitch;
    s32 near;
    s32 volume;
    s32 most;
    s32 side;
    s32 left;
    s32 right;
    s32 mode;
    s32 known;
    s32 distance;

    if (state->splitScreen) {
        s32 distance2 = object->position;
        s32 behind = state->unk1CC;
        s32 length = state->tunnelLength;

        distance = distance2 - state->cameraPosition;
        if (distance < behind) {
            distance += length;
        }
        distance2 -= state->cameraPosition2;
        if (distance2 < behind) {
            distance2 += length;
        }
        if (distance2 < distance) {
            distance = distance2;
        }
    } else {
        distance = object->position - state->cameraPosition;
        if (distance < state->unk1CC) {
            distance += state->tunnelLength;
        }
    }
    if (flags & 1) {
        if ((u32) distance >= 0x363D) {
            distance = 0x363C;
        }
    }
    volume = 0x3830 - distance;
    if (volume >= 0x4000) {
        volume = 0x3FFF;
    }
    if (volume > 0) {
        if (sound & 0x200) {
            sound -= 0x200;
            volume >>= 1;
        }
        near = volume;
        volume = near * D_8008E884.values[SETTING_SFX] >> 5;
        side = state->screenWidth / 2 - object->screenX;
        most = D_8008F78C;
        if (side > 0) {
            if (side > 192) {
                side = 192;
            }
            side = 255 - side;
            right = side * volume >> 8;
            left = volume;
            if (right >= most) {
                right = most;
            }
        } else {
            side = -side;
            if (side > 192) {
                side = 192;
            }
            side = 255 - side;
            left = side * volume >> 8;
            right = volume;
            if (left >= most) {
                left = most;
            }
        }
        known = func_8004BFD4(&bit, &oldBit, sound);
        mode = D_8008F6B0;
        SpuSetKey(0, oldBit | bit);
        if (mode) {
            if (near < 7000 || near > 10000) {
                SpuSetReverbVoice(1, bit);
            } else {
                SpuSetReverbVoice(0, bit);
            }
        } else if (near > 10000) {
            SpuSetReverbVoice(0, bit);
        } else if (near < 7000) {
            right = -right;
            SpuSetReverbVoice(0, bit);
        } else {
            SpuSetReverbVoice(1, bit);
        }
        if (mode == 2) {
            right = (left + right) >> 1;
            left = right;
        }
        D_8008F960.voice = bit;
        if ((flags & 2) && mode == 0) {
            right = -right;
        }
        sides = &D_8008F960.volume;
        sides->left = left;
        sides->right = right;
        if (known) {
            D_8008F960.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR;
            SpuSetKeyOnWithAttr(&D_8008F960);
        } else {
            D_8008F960.mask = SPU_VOICE_VOLL | SPU_VOICE_VOLR | SPU_VOICE_PITCH | SPU_VOICE_WDSA;
            from = &D_8007F928[sound];
            addr = from->addr;
            pitch = from->pitch;
            D_8008F960.addr = addr;
            D_8008F960.pitch = pitch;
            SpuSetKeyOnWithAttr(&D_8008F960);
        }
    }
}

/* the pause: the sounds and the CD stop, and go on where they were */
void func_8004DE38(GameState *state) {
    s32 flags = state->flags;

    flags ^= 1;
    if (flags & 1) {
        if (state->gameState == STATE_PLAY) {
            D_8008FA88 = D_8008E884;
            D_8008E884.values[SETTING_AMBIENT] = 0;
            func_8004C914();
            func_8004D384(state);
            func_8004D0B0();
            state->flags = flags;
        }
    } else {
        flags &= ~0x200;
        D_8008E884 = D_8008FA88;
        func_8004C914();
        func_8004D384(state);
        func_8004D0D0();
        state->flags = flags;
    }
}
