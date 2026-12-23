/* C20H25N3O: the host's side of port/spu's libspu. */
#ifndef PORT_SPU_LIBSPU_PORT_H
#define PORT_SPU_LIBSPU_PORT_H

#include <stddef.h>
#include <stdint.h>

#include "spu.h"

#ifdef __cplusplus
extern "C" {
#endif

/* attaches an SPU (NULL: one of its own, created on the first call of any
   library function) */
void libspu_port_init(PsxSpu *spu);
PsxSpu *libspu_port_spu(void);

/* the SPU's registers, by their offset from 0x1F801C00 */
void libspu_reg_write(unsigned reg, uint16_t value);
uint16_t libspu_reg_read(unsigned reg);

/* finds the reverb modes' values in an executable of the game's (N2O.EXE)
   and keeps them: 0, or -1 when they aren't there */
int libspu_port_load_tables(const void *exe, size_t size);

/* the next frames samples of the SPU's output (interleaved stereo s16):
   first those the libraries' waits already ran the SPU for, then new ones.
   The host calls it for every sample it plays: 735 a frame at 60 Hz (us),
   882 at 50 Hz (eu). */
void libspu_port_render(int16_t *out, size_t frames);
/* the same, with the SPU's high-quality output beside it (hq: interleaved
   stereo floats in 16-bit units, or NULL; psxspu_set_hq) */
void libspu_port_render_hq(int16_t *out, float *hq, size_t frames);
/* the samples the waits have run ahead of the host's renders */
size_t libspu_port_ahead(void);

/* calls the callbacks of the interrupts since the last call (a transfer's
   end, SpuSetTransferCallback; the SPU's IRQ, SpuSetIRQCallback).  A
   transfer is over at once here, but on the PlayStation the call that starts
   it returns first, which its caller may depend on: so the callbacks come
   from here, at VSync, in port_idle() and between the samples rendered.
   1 when there was one. */
int libspu_port_poll(void);
/* an emulator's timing followed (port.h): from now on the host makes those
   callbacks itself, when the emulator's came, and none comes from here */
void libspu_port_callbacks_by_host(void);
void libspu_port_transfer_callback(void);
void libspu_port_irq_callback(void);
/* --timing: `call` is called as SpuNSetVoiceAttr is entered, `write` before
   each write to a voice's registers */
void libspu_port_set_voice_call(void (*call)(void), void (*write)(void));

/* sees every register write, DMA transfer and wait the libraries do, in
   order (the replay tests): kind 0 a register write (reg, value), 1 a DMA
   write (data, n halfwords), 2 a DMA read (n), 3 a wait (n samples) */
typedef void (*LibspuTrace)(void *ctx, int kind, unsigned reg, uint16_t value, const uint16_t *data, size_t n);
void libspu_port_set_trace(LibspuTrace fn, void *ctx);

/* what the libraries' register reads give, from what the SPU has (the
   replay tests: snd_replay's --emu-timing, an emulator's ENVX); NULL: the
   SPU's own */
typedef uint16_t (*LibspuReadHook)(void *ctx, unsigned reg, uint16_t value);
void libspu_port_set_read_hook(LibspuReadHook fn, void *ctx);

/* samples a wait of the libraries' (_spu_FwaitFs, a busy loop of 240
   iterations) runs the SPU for: about 6300 CPU cycles in PCSX-ReARMed */
#define LIBSPU_WAIT_SAMPLES 8

#ifdef __cplusplus
}
#endif

#endif /* PORT_SPU_LIBSPU_PORT_H */
