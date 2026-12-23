/* C20H25N3O: what the port's Psy-Q libraries (port/psyq, port/gte,
   port/gpu) and the host (port/host) give each other.  Not seen by the
   game's C, which knows only include/psyq/'s declarations. */
#ifndef PORT_H
#define PORT_H

#include <stddef.h>
#include <stdint.h>

/* The disc's data is read as it is, into the game's structures: the port
   runs on little-endian hosts (docs/PORT.md, "Hosts"). */
#if __BYTE_ORDER__ != __ORDER_LITTLE_ENDIAN__
#error "C20H25N3O's port needs a little-endian host"
#endif

/* the vertical blanks a second (the sound's 735 or 882 samples each), and
   the pace a window keeps */
#if VERSION_EU /* (common.h has the other as 0) */
#define PORT_VBLANK_HZ 50
#define PORT_VBLANK_RATE 50.0
#else
#define PORT_VBLANK_HZ 60
#define PORT_VBLANK_RATE 59.94
#endif

/* ---- the log (stderr; -q quiets it) ---- */
void port_log(const char *fmt, ...) __attribute__((format(__printf__, 1, 2)));
/* a stub's first call, once per name (port/psyq: what isn't written yet) */
void port_stub(const char *name);
#define PORT_STUB() port_stub(__func__)
/* a function of the game's that has no C yet: says which and exits with 3 */
void port_missing(const char *name) __attribute__((noreturn));
/* rand()'s seed (port/psyq/libc.c); srand() sets it */
uint32_t port_rand_seed(void);
void port_rand_start(void); /* a program starts: the seed is 0 again */
/* the run can't go on: says why and exits */
void port_fatal(const char *fmt, ...) __attribute__((format(__printf__, 1, 2), noreturn));

/* ---- the disc (port/host/disc.c: a bin/cue image, its data track's ISO 9660) ---- */
/* the version the disc is ("us", "eu"), from its executable's name */
const char *port_disc_version(void);
/* the executable's name on the disc, as SYSTEM.CNF's BOOT line has it ("SLUS_006.37") */
const char *port_disc_exe_name(void);
/* a file by its ISO 9660 name ("\\DIR\\FOO.BIN;1", CdSearchFile's): its
   first sector (an absolute sector number, 150 = 00:02:00) and size; 0 if
   it isn't there */
int port_disc_find(const char *name, uint32_t *lba, uint32_t *size);
/* n sectors' 2048 data bytes from sector lba on (mode 2 form 1, or mode 1);
   0 past the end of the track */
int port_disc_read(uint32_t lba, void *buf, uint32_t n);
/* n raw 2352-byte sectors (the subheader, for XA's and the movies) */
int port_disc_read_raw(uint32_t lba, void *buf, uint32_t n);
/* the tracks: how many, and where each starts (absolute sectors) */
int port_disc_tracks(void);
uint32_t port_disc_track_start(int track);
/* the sector after the track's last (its .bin's end: the next track's
   pregap isn't in the image's sectors), and whether it is an audio track */
uint32_t port_disc_track_end(int track);
int port_disc_track_audio(int track);

/* ---- the frame (port/host/main.c) ---- */
/* the end of a vertical blank: the window shows the picture, the input is
   read, the host keeps the pace (60 Hz; 50 Hz for eu), the run stops after
   --frames; VSync() calls it */
void port_host_vblank(void);
/* vertical blanks since the start */
extern uint32_t port_vblanks;

/* ---- the CD drive's clock and its audio (port/psyq/libcd.c), for the
   host's sound (port/host/audio.c) ---- */
/* the SPU's samples (1/44100 s) until the drive's next sector, at least 1;
   UINT32_MAX while it is neither reading nor playing */
uint32_t port_cdrom_until(void);
/* the drive moves on `samples` (at most port_cdrom_until()'s): the sector
   due then is read (to the CD audio, the ring, or the CPU's callback) */
void port_cdrom_advance(uint32_t samples);
/* the SPU's CD input (psxspu_set_cd_input's PsxSpuCdInput): one 44100 Hz
   stereo frame of the CD's audio, through CdMix's volumes */
void port_cdrom_audio(void *ctx, int16_t out[2]);
/* the drive's CD audio for the next `samples` samples, taken before they
   are rendered (on the drive's clock: the SPU's CD input plays them a fixed
   PORT_CDROM_LEAD samples later, so libspu's waits, which run the SPU ahead
   of the host, never take them early) */
void port_cdrom_feed(uint32_t samples);
#define PORT_CDROM_LEAD 256
/* the high-quality CD audio beside it (psxspu_set_cd_input_hq): the frame
   port_cdrom_audio() just gave, resampled by port/xa's windowed sinc */
void port_cdrom_audio_hq(void *ctx, float out[2]);
void port_cdrom_set_hq(int on);

/* ---- what the VSync interrupt does besides libetc's and libapi's
   (port/host/audio.c): the frame's sound rendered,
   with the CD drive's sectors in their time; libetc's vertical blank
   calls it last ---- */
void port_vsync_hooks(void);

/* ---- the memory cards (port/host/cards.c): slot 0 or 1's card image,
   1024 frames of 128 bytes as the card stores them, NULL when the slot is
   empty; port_card_flush() writes it to its file (at the end of each
   operation that changed it) ---- */
uint8_t *port_card_image(int slot);
void port_card_flush(int slot);
/* port/psyq/libcard.c: a card put in or taken out (the new card's flag
   set, as the hardware sets it on insertion) */
void port_card_changed(int slot);

/* ---- the controllers (port/host/input.c) ---- */
/* the pad in port `port` (0, 1) as the PlayStation's digital pad sends
   its buttons: active low, bit 0 SELECT ... bit 15 SQUARE */
uint16_t port_pad_buttons(int port);
/* whether a pad is plugged in port `port`: 1 always; 2 when something can
   drive it (a script's 2: buttons, a second game controller, --keyboard 2), else the BIOS reads no pad there, as the
   emulator's run without one */
int port_pad_present(int port);

/* the kind that pad answers when analog (0x73 a DualShock in its analog
   mode, 0x53 the analog joystick; 0: the digital pad), its sticks in
   sticks[] as it sends them: RX RY LX LY, 0x80 centred */
int port_pad_analog(int port, uint8_t sticks[4]);
/* its two motors, at each vertical blank: the fast one on or off, the slow
   one from 0 to 255 */
void port_pad_motors(int port, int fast, int slow);

/* one vertical blank, as VSync() runs it (port/psyq/libetc.c): the
   picture, the input, the pace, then what the interrupt does */
void port_vblank(void);
/* A loop of the game's that waits for what an interrupt changes (a counter
   the vertical blank's callback steps, a movie's picture decoded) calls this
   on the port, which has no interrupts: it runs what is due next, else the
   next vertical blank. */
void port_idle(void);
/* The same in a wait that gives up after `timeout` turns, of which the
   PlayStation makes `turns` in a vertical blank's time. */
int32_t port_idle_turns(int32_t timeout, int32_t turns);
#define port_idle_until(timeout, turns) ((timeout) = port_idle_turns(timeout, turns))

/* --card-timing (off): the memory card takes the console's time (libcard) */
extern int port_card_timing;

/* --drive-timing (off): the drive's seeks, spin-up and reads take the
   console's time (libcd); by default the port loads as fast as it can and
   keeps only the streams' pace (movies, XA, CD audio) */
extern int port_drive_timing;

/* ---- an emulator's timing followed (port/host/timing.c with
   PORT_TIMING, else port/psyq/timing.c: none) ----
   For the game's C checked against an emulator's run, the libraries take a call's answer, and
   when a callback comes, from an emulator's run in place of the port's own. */
enum {
    PORT_T_VSYNC, PORT_T_DRAWSYNC, PORT_T_CDSYNC, PORT_T_CDREADY, PORT_T_CDCONTROL, PORT_T_CDCONTROLF,
    PORT_T_CDCONTROLB, PORT_T_CDGETSECTOR, PORT_T_CDSEARCHFILE, PORT_T_CDINIT, PORT_T_DECDCTINSYNC,
    PORT_T_DECDCTOUTSYNC, PORT_T_CDDISKREADY, PORT_T_CDREADSYNC, PORT_T_CDREAD, PORT_T_SPUTRANSFER, PORT_T_TESTEVENT,
    /* callbacks, which the emulator's interrupts made */
    PORT_T_VSYNC_CB, PORT_T_CDSYNC_CB, PORT_T_CDREADY_CB, PORT_T_CDEVENT, PORT_T_DECDCTOUT_CB, PORT_T_SPU_TRANSFER_CB,
    PORT_T_SPU_IRQ_CB, PORT_T_CARD_EVENT, PORT_T_CARD_EVENT_LAST = PORT_T_CARD_EVENT + 7,
    PORT_T_PAD, PORT_T_PAD_LAST = PORT_T_PAD + 1,
    /* calls that only bring the frame */
    PORT_T_SYNC_ONLY, PORT_T_SETDISPMASK = PORT_T_SYNC_ONLY, PORT_T_PUTDISPENV, PORT_T_LOADIMAGE, PORT_T_DRAWOTAG,
    PORT_T_SPUVOICE,
    PORT_TIMING_HOOKS
};
/* whether one is followed */
int port_timing_following(void);
/* a call of the game's: 1 and *value what the emulator's returned (kind R,
   or its first argument, kind E), 0 if there is none to follow */
int port_timing_call(int hook, char kind, long key, uint32_t *value);
/* the words the last call of the hook wrote; NULL: none */
const uint32_t *port_timing_words(int hook, uint32_t *n);
/* what makes a callback of the emulator's in the port */
void port_timing_set_callback(int hook, void (*fn)(uint32_t a0, uint32_t a1));
/* what the port has where the emulator had `theirs`: it fails if they differ */
void port_timing_same(const char *what, uint32_t ours, uint32_t theirs);
/* port_idle()'s turn: 1 when the emulator's timing gave it */
int port_timing_idle(void);
/* 1 when the emulator's main line went on where the port still waits */
int port_timing_went_on(void);

#endif /* PORT_H */
