/* C20H25N3O: what boot and new have that is no C: their packed pictures,
   which are the player's (the build only knows where they are, gen/
   program_data.c from port/tools/program_data.py), and the handwritten
   unpacker. */
#include <stdlib.h>
#include <string.h>

#include "host.h"
#include "program_data.h"
#include "psyq/libapi.h"

/* the pictures out of the disc's programs */
void host_program_data_load(void) {
    const PortProgramData *d;

    for (d = port_program_data; d->data; d++) {
        const char *name = d->file ? d->file : port_disc_exe_name();
        struct XF_HDR header;
        uint32_t size, at;
        uint8_t *exe = host_disc_load(name, &size);

        if (!exe || size < 0x800) {
            port_fatal("no %s on the disc\n", name);
        }
        memcpy(&header, exe, sizeof(header));
        at = d->addr - header.exec.t_addr + 0x800;
        if (d->addr < header.exec.t_addr || at > size || size - at < d->size) {
            port_fatal("%s isn't the program this one is built for\n", name);
        }
        memcpy(d->data, exe + at, d->size);
        free(exe);
    }
}

/* The packing (docs/ASSETS.md, "Packing", and tools/pack.py). */
static void unpack(const u8 *in, u8 *out) {
    for (;;) {
        u32 c = *in++;
        u32 n = c & 15, i;

        if (c == 0) {
            return;
        }
        if (c < 0x40) { /* bytes as they are */
            memcpy(out, in, c);
            in += c;
            out += c;
        } else if (c < 0x50) { /* bytes that rise as the last two */
            u8 step = (u8) (out[-1] - out[-2]);

            for (n += 3; n; n--, out++) {
                *out = (u8) (out[-1] + step);
            }
        } else if (c < 0x60) { /* halfwords that do */
            u16 now = (u16) (out[-2] | out[-1] << 8);
            u16 step = (u16) (now - (out[-4] | out[-3] << 8));

            for (n += 2; n; n--, out += 2) {
                now = (u16) (now + step);
                out[0] = (u8) now;
                out[1] = (u8) (now >> 8);
            }
        } else { /* copies: how many bytes, from how far back */
            u32 back;

            if (c < 0x70) {
                back = 1;
                n += 3;
            } else if (c < 0x80) {
                back = 2;
                n = (n + 2) * 2;
            } else if (c < 0xC0) {
                back = (c & 63) + 3;
                n = 3;
            } else if (c < 0xE0) {
                back = ((c & 3) << 8 | *in++) + 3;
                n = (c >> 2 & 7) + 4;
            } else {
                back = ((c & 31) << 8 | *in++) + 3;
                n = *in++ + 5u;
            }
            for (i = 0; i < n; i++, out++) {
                *out = out[-(ptrdiff_t) back];
            }
        }
    }
}

/* each program has it at an address of its own */
void func_boot_80010974(u32 *packed, u32 *out);
void func_new_800215F4(u32 *packed, u32 *out);
void func_8008DAEC(u32 *packed, u32 *out);

void func_boot_80010974(u32 *packed, u32 *out) {
    unpack((const u8 *) packed, (u8 *) out);
}

void func_new_800215F4(u32 *packed, u32 *out) {
    unpack((const u8 *) packed, (u8 *) out);
}

void func_8008DAEC(u32 *packed, u32 *out) {
    unpack((const u8 *) packed, (u8 *) out);
}
