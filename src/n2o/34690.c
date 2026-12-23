#include "common.h"
#include "n2o/2AE10.h"
#include "n2o/34594.h"
#include "n2o/34690.h"
#include "n2o/38494.h"
#include "n2o/4E944.h"
#include "psyq/libc.h"
#include "psyq/libcd.h"
#include "psyq/libetc.h"
#include "psyq/libgpu.h"

/* the strings are named because our GCC emits an initializer's last to first
   (docs/DECOMPILING.md, "Pitfalls") */
#if VERSION_EU
static char D_8008FF84[] = "Please replace N2O disc";
static char D_8008FFA0[] = "Scanning";
static char D_8008FFAC[] = "Loading";
static char D_8008FFB4[] = "Disc Error try cleaning disc";
static char D_80091BB8_eu[] = "Disc retry";
char *D_8008FFDC[MESSAGE_COUNT] = { D_8008FF84, D_8008FFA0, D_8008FFAC, D_8008FFB4, D_80091BB8_eu };
static char D_80091BD8_eu[] = "Insera el disco N2O";
static char D_80091BEC_eu[] = "Explorando";
static char D_80091BF8_eu[] = "Cargando";
static char D_80091C04_eu[] = "Error. Limpia Disco";
static char D_80091C18_eu[] = "Disco vuelva a leer";
char *D_80091C2C_eu[MESSAGE_COUNT] = { D_80091BD8_eu, D_80091BEC_eu, D_80091BF8_eu, D_80091C04_eu, D_80091C18_eu };
static char D_80091C40_eu[] = "inserer le disque N2O";
static char D_80091C58_eu[] = "Verification";
static char D_80091C68_eu[] = "Chargement";
static char D_80091C74_eu[] = "Nettoyez le disque";
static char D_80091C88_eu[] = "Essai Disque";
char *D_80091C98_eu[MESSAGE_COUNT] = { D_80091C40_eu, D_80091C58_eu, D_80091C68_eu, D_80091C74_eu, D_80091C88_eu };
static char D_80091CAC_eu[] = "Legen Sie die N2O Disc ein";
static char D_80091CC8_eu[] = "Lese";
static char D_80091CD0_eu[] = "Lade";
static char D_80091CD8_eu[] = "Disc Fehler.  Linse reinigen";
static char D_80091CF8_eu[] = "Lese Disc erneut";
static char D_80091D0C_eu[] = "Legen Sie die N2O Diskette ein";
/* one more than are used */
char *D_80091D2C_eu[MESSAGE_COUNT + 1] = {
    D_80091CAC_eu, D_80091CC8_eu, D_80091CD0_eu, D_80091CD8_eu, D_80091CF8_eu,
    D_80091D0C_eu,
};
static char D_80091D44_eu[] = "Inserar o disco N2O";
static char D_80091D58_eu[] = "A Verificar";
static char D_80091D64_eu[] = "A Carregar";
static char D_80091D70_eu[] = "Limpar o Disco";
static char D_80091D80_eu[] = "Nova tentativa";
char *D_80091D90_eu[MESSAGE_COUNT] = { D_80091D44_eu, D_80091D58_eu, D_80091D64_eu, D_80091D70_eu, D_80091D80_eu };
static char D_80091DA4_eu[] = "Inserire il disco di N2O";
static char D_80091DC0_eu[] = "In scansione";
static char D_80091DD0_eu[] = "In caricamento";
static char D_80091DE0_eu[] = "Errore. Disco sporco ";
static char D_80091DF8_eu[] = "Nuovo tentativo";
char *D_80091E08_eu[MESSAGE_COUNT] = { D_80091DA4_eu, D_80091DC0_eu, D_80091DD0_eu, D_80091DE0_eu, D_80091DF8_eu };
#else
static char D_8008FF84[] = "Please replace N2O in drive";
static char D_8008FFA0[] = "Scanning";
static char D_8008FFAC[] = "Loading";
static char D_8008FFB4[] = "CD Error try cleaning disk";
static char D_8008FFD0[] = "CD retry";
char *D_8008FFDC[MESSAGE_COUNT] = { D_8008FF84, D_8008FFA0, D_8008FFAC, D_8008FFB4, D_8008FFD0 };
#endif
u32 *D_8008FFF0 = 0; /* func_800553FC's place in the TIMs */
/* arc tangents, func_8005670C's: of n / 1024 */
u16 D_800834E0[1024] = {
    0, 1, 2, 2, 3, 3, 4, 5,
    5, 6, 7, 7, 8, 9, 9, 0xA,
    0xA, 0xB, 0xC, 0xC, 0xD, 0xE, 0xE, 0xF,
    0x10, 0x10, 0x11, 0x11, 0x12, 0x13, 0x13, 0x14,
    0x15, 0x15, 0x16, 0x17, 0x17, 0x18, 0x18, 0x19,
    0x1A, 0x1A, 0x1B, 0x1C, 0x1C, 0x1D, 0x1E, 0x1E,
    0x1F, 0x1F, 0x20, 0x21, 0x21, 0x22, 0x23, 0x23,
    0x24, 0x24, 0x25, 0x26, 0x26, 0x27, 0x28, 0x28,
    0x29, 0x2A, 0x2A, 0x2B, 0x2B, 0x2C, 0x2D, 0x2D,
    0x2E, 0x2F, 0x2F, 0x30, 0x31, 0x31, 0x32, 0x32,
    0x33, 0x34, 0x34, 0x35, 0x36, 0x36, 0x37, 0x37,
    0x38, 0x39, 0x39, 0x3A, 0x3B, 0x3B, 0x3C, 0x3D,
    0x3D, 0x3E, 0x3E, 0x3F, 0x40, 0x40, 0x41, 0x42,
    0x42, 0x43, 0x43, 0x44, 0x45, 0x45, 0x46, 0x47,
    0x47, 0x48, 0x49, 0x49, 0x4A, 0x4A, 0x4B, 0x4C,
    0x4C, 0x4D, 0x4E, 0x4E, 0x4F, 0x4F, 0x50, 0x51,
    0x51, 0x52, 0x53, 0x53, 0x54, 0x54, 0x55, 0x56,
    0x56, 0x57, 0x58, 0x58, 0x59, 0x59, 0x5A, 0x5B,
    0x5B, 0x5C, 0x5D, 0x5D, 0x5E, 0x5E, 0x5F, 0x60,
    0x60, 0x61, 0x62, 0x62, 0x63, 0x63, 0x64, 0x65,
    0x65, 0x66, 0x67, 0x67, 0x68, 0x68, 0x69, 0x6A,
    0x6A, 0x6B, 0x6B, 0x6C, 0x6D, 0x6D, 0x6E, 0x6F,
    0x6F, 0x70, 0x70, 0x71, 0x72, 0x72, 0x73, 0x74,
    0x74, 0x75, 0x75, 0x76, 0x77, 0x77, 0x78, 0x78,
    0x79, 0x7A, 0x7A, 0x7B, 0x7C, 0x7C, 0x7D, 0x7D,
    0x7E, 0x7F, 0x7F, 0x80, 0x80, 0x81, 0x82, 0x82,
    0x83, 0x83, 0x84, 0x85, 0x85, 0x86, 0x87, 0x87,
    0x88, 0x88, 0x89, 0x8A, 0x8A, 0x8B, 0x8B, 0x8C,
    0x8D, 0x8D, 0x8E, 0x8E, 0x8F, 0x90, 0x90, 0x91,
    0x91, 0x92, 0x93, 0x93, 0x94, 0x94, 0x95, 0x96,
    0x96, 0x97, 0x98, 0x98, 0x99, 0x99, 0x9A, 0x9B,
    0x9B, 0x9C, 0x9C, 0x9D, 0x9E, 0x9E, 0x9F, 0x9F,
    0xA0, 0xA1, 0xA1, 0xA2, 0xA2, 0xA3, 0xA4, 0xA4,
    0xA5, 0xA5, 0xA6, 0xA6, 0xA7, 0xA8, 0xA8, 0xA9,
    0xA9, 0xAA, 0xAB, 0xAB, 0xAC, 0xAC, 0xAD, 0xAE,
    0xAE, 0xAF, 0xAF, 0xB0, 0xB1, 0xB1, 0xB2, 0xB2,
    0xB3, 0xB4, 0xB4, 0xB5, 0xB5, 0xB6, 0xB6, 0xB7,
    0xB8, 0xB8, 0xB9, 0xB9, 0xBA, 0xBB, 0xBB, 0xBC,
    0xBC, 0xBD, 0xBE, 0xBE, 0xBF, 0xBF, 0xC0, 0xC0,
    0xC1, 0xC2, 0xC2, 0xC3, 0xC3, 0xC4, 0xC5, 0xC5,
    0xC6, 0xC6, 0xC7, 0xC7, 0xC8, 0xC9, 0xC9, 0xCA,
    0xCA, 0xCB, 0xCB, 0xCC, 0xCD, 0xCD, 0xCE, 0xCE,
    0xCF, 0xCF, 0xD0, 0xD1, 0xD1, 0xD2, 0xD2, 0xD3,
    0xD3, 0xD4, 0xD5, 0xD5, 0xD6, 0xD6, 0xD7, 0xD7,
    0xD8, 0xD9, 0xD9, 0xDA, 0xDA, 0xDB, 0xDB, 0xDC,
    0xDD, 0xDD, 0xDE, 0xDE, 0xDF, 0xDF, 0xE0, 0xE1,
    0xE1, 0xE2, 0xE2, 0xE3, 0xE3, 0xE4, 0xE4, 0xE5,
    0xE6, 0xE6, 0xE7, 0xE7, 0xE8, 0xE8, 0xE9, 0xEA,
    0xEA, 0xEB, 0xEB, 0xEC, 0xEC, 0xED, 0xED, 0xEE,
    0xEF, 0xEF, 0xF0, 0xF0, 0xF1, 0xF1, 0xF2, 0xF2,
    0xF3, 0xF4, 0xF4, 0xF5, 0xF5, 0xF6, 0xF6, 0xF7,
    0xF7, 0xF8, 0xF8, 0xF9, 0xFA, 0xFA, 0xFB, 0xFB,
    0xFC, 0xFC, 0xFD, 0xFD, 0xFE, 0xFE, 0xFF, 0x100,
    0x100, 0x101, 0x101, 0x102, 0x102, 0x103, 0x103, 0x104,
    0x104, 0x105, 0x106, 0x106, 0x107, 0x107, 0x108, 0x108,
    0x109, 0x109, 0x10A, 0x10A, 0x10B, 0x10B, 0x10C, 0x10D,
    0x10D, 0x10E, 0x10E, 0x10F, 0x10F, 0x110, 0x110, 0x111,
    0x111, 0x112, 0x112, 0x113, 0x113, 0x114, 0x114, 0x115,
    0x116, 0x116, 0x117, 0x117, 0x118, 0x118, 0x119, 0x119,
    0x11A, 0x11A, 0x11B, 0x11B, 0x11C, 0x11C, 0x11D, 0x11D,
    0x11E, 0x11E, 0x11F, 0x120, 0x120, 0x121, 0x121, 0x122,
    0x122, 0x123, 0x123, 0x124, 0x124, 0x125, 0x125, 0x126,
    0x126, 0x127, 0x127, 0x128, 0x128, 0x129, 0x129, 0x12A,
    0x12A, 0x12B, 0x12B, 0x12C, 0x12C, 0x12D, 0x12D, 0x12E,
    0x12E, 0x12F, 0x12F, 0x130, 0x130, 0x131, 0x131, 0x132,
    0x133, 0x133, 0x134, 0x134, 0x135, 0x135, 0x136, 0x136,
    0x137, 0x137, 0x138, 0x138, 0x139, 0x139, 0x13A, 0x13A,
    0x13B, 0x13B, 0x13C, 0x13C, 0x13D, 0x13D, 0x13E, 0x13E,
    0x13F, 0x13F, 0x140, 0x140, 0x141, 0x141, 0x142, 0x142,
    0x142, 0x143, 0x143, 0x144, 0x144, 0x145, 0x145, 0x146,
    0x146, 0x147, 0x147, 0x148, 0x148, 0x149, 0x149, 0x14A,
    0x14A, 0x14B, 0x14B, 0x14C, 0x14C, 0x14D, 0x14D, 0x14E,
    0x14E, 0x14F, 0x14F, 0x150, 0x150, 0x151, 0x151, 0x152,
    0x152, 0x153, 0x153, 0x154, 0x154, 0x154, 0x155, 0x155,
    0x156, 0x156, 0x157, 0x157, 0x158, 0x158, 0x159, 0x159,
    0x15A, 0x15A, 0x15B, 0x15B, 0x15C, 0x15C, 0x15D, 0x15D,
    0x15D, 0x15E, 0x15E, 0x15F, 0x15F, 0x160, 0x160, 0x161,
    0x161, 0x162, 0x162, 0x163, 0x163, 0x164, 0x164, 0x164,
    0x165, 0x165, 0x166, 0x166, 0x167, 0x167, 0x168, 0x168,
    0x169, 0x169, 0x16A, 0x16A, 0x16A, 0x16B, 0x16B, 0x16C,
    0x16C, 0x16D, 0x16D, 0x16E, 0x16E, 0x16F, 0x16F, 0x170,
    0x170, 0x170, 0x171, 0x171, 0x172, 0x172, 0x173, 0x173,
    0x174, 0x174, 0x174, 0x175, 0x175, 0x176, 0x176, 0x177,
    0x177, 0x178, 0x178, 0x179, 0x179, 0x179, 0x17A, 0x17A,
    0x17B, 0x17B, 0x17C, 0x17C, 0x17D, 0x17D, 0x17D, 0x17E,
    0x17E, 0x17F, 0x17F, 0x180, 0x180, 0x181, 0x181, 0x181,
    0x182, 0x182, 0x183, 0x183, 0x184, 0x184, 0x184, 0x185,
    0x185, 0x186, 0x186, 0x187, 0x187, 0x187, 0x188, 0x188,
    0x189, 0x189, 0x18A, 0x18A, 0x18B, 0x18B, 0x18B, 0x18C,
    0x18C, 0x18D, 0x18D, 0x18E, 0x18E, 0x18E, 0x18F, 0x18F,
    0x190, 0x190, 0x191, 0x191, 0x191, 0x192, 0x192, 0x193,
    0x193, 0x193, 0x194, 0x194, 0x195, 0x195, 0x196, 0x196,
    0x196, 0x197, 0x197, 0x198, 0x198, 0x199, 0x199, 0x199,
    0x19A, 0x19A, 0x19B, 0x19B, 0x19B, 0x19C, 0x19C, 0x19D,
    0x19D, 0x19D, 0x19E, 0x19E, 0x19F, 0x19F, 0x1A0, 0x1A0,
    0x1A0, 0x1A1, 0x1A1, 0x1A2, 0x1A2, 0x1A2, 0x1A3, 0x1A3,
    0x1A4, 0x1A4, 0x1A4, 0x1A5, 0x1A5, 0x1A6, 0x1A6, 0x1A6,
    0x1A7, 0x1A7, 0x1A8, 0x1A8, 0x1A9, 0x1A9, 0x1A9, 0x1AA,
    0x1AA, 0x1AB, 0x1AB, 0x1AB, 0x1AC, 0x1AC, 0x1AD, 0x1AD,
    0x1AD, 0x1AE, 0x1AE, 0x1AF, 0x1AF, 0x1AF, 0x1B0, 0x1B0,
    0x1B0, 0x1B1, 0x1B1, 0x1B2, 0x1B2, 0x1B2, 0x1B3, 0x1B3,
    0x1B4, 0x1B4, 0x1B4, 0x1B5, 0x1B5, 0x1B6, 0x1B6, 0x1B6,
    0x1B7, 0x1B7, 0x1B8, 0x1B8, 0x1B8, 0x1B9, 0x1B9, 0x1B9,
    0x1BA, 0x1BA, 0x1BB, 0x1BB, 0x1BB, 0x1BC, 0x1BC, 0x1BD,
    0x1BD, 0x1BD, 0x1BE, 0x1BE, 0x1BE, 0x1BF, 0x1BF, 0x1C0,
    0x1C0, 0x1C0, 0x1C1, 0x1C1, 0x1C2, 0x1C2, 0x1C2, 0x1C3,
    0x1C3, 0x1C3, 0x1C4, 0x1C4, 0x1C5, 0x1C5, 0x1C5, 0x1C6,
    0x1C6, 0x1C6, 0x1C7, 0x1C7, 0x1C8, 0x1C8, 0x1C8, 0x1C9,
    0x1C9, 0x1C9, 0x1CA, 0x1CA, 0x1CB, 0x1CB, 0x1CB, 0x1CC,
    0x1CC, 0x1CC, 0x1CD, 0x1CD, 0x1CD, 0x1CE, 0x1CE, 0x1CF,
    0x1CF, 0x1CF, 0x1D0, 0x1D0, 0x1D0, 0x1D1, 0x1D1, 0x1D1,
    0x1D2, 0x1D2, 0x1D3, 0x1D3, 0x1D3, 0x1D4, 0x1D4, 0x1D4,
    0x1D5, 0x1D5, 0x1D5, 0x1D6, 0x1D6, 0x1D7, 0x1D7, 0x1D7,
    0x1D8, 0x1D8, 0x1D8, 0x1D9, 0x1D9, 0x1D9, 0x1DA, 0x1DA,
    0x1DA, 0x1DB, 0x1DB, 0x1DC, 0x1DC, 0x1DC, 0x1DD, 0x1DD,
    0x1DD, 0x1DE, 0x1DE, 0x1DE, 0x1DF, 0x1DF, 0x1DF, 0x1E0,
    0x1E0, 0x1E0, 0x1E1, 0x1E1, 0x1E1, 0x1E2, 0x1E2, 0x1E3,
    0x1E3, 0x1E3, 0x1E4, 0x1E4, 0x1E4, 0x1E5, 0x1E5, 0x1E5,
    0x1E6, 0x1E6, 0x1E6, 0x1E7, 0x1E7, 0x1E7, 0x1E8, 0x1E8,
    0x1E8, 0x1E9, 0x1E9, 0x1E9, 0x1EA, 0x1EA, 0x1EA, 0x1EB,
    0x1EB, 0x1EB, 0x1EC, 0x1EC, 0x1EC, 0x1ED, 0x1ED, 0x1ED,
    0x1EE, 0x1EE, 0x1EE, 0x1EF, 0x1EF, 0x1EF, 0x1F0, 0x1F0,
    0x1F0, 0x1F1, 0x1F1, 0x1F1, 0x1F2, 0x1F2, 0x1F2, 0x1F3,
    0x1F3, 0x1F3, 0x1F4, 0x1F4, 0x1F4, 0x1F5, 0x1F5, 0x1F5,
    0x1F6, 0x1F6, 0x1F6, 0x1F7, 0x1F7, 0x1F7, 0x1F8, 0x1F8,
    0x1F8, 0x1F9, 0x1F9, 0x1F9, 0x1FA, 0x1FA, 0x1FA, 0x1FB,
    0x1FB, 0x1FB, 0x1FC, 0x1FC, 0x1FC, 0x1FD, 0x1FD, 0x1FD,
    0x1FE, 0x1FE, 0x1FE, 0x1FF, 0x1FF, 0x1FF, 0x1FF, 0x200,
};
/* func_800567DC's */
u32 D_8008FFF4[10] = { 1000000000, 100000000, 10000000, 1000000, 100000, 10000, 1000, 100, 10, 1 };

/* a file's size; the first time, looks it up on the disc */
s32 func_80055390(LoadFile *file) {
    if (file->size != 0) {
        return file->size;
    }
    if (file->name == 0) {
        return 0;
    }
    if (func_80055294(&file->file, file->name) == 0) {
        return 0;
    }
    file->size = file->file.size;
    return file->size;
}

/* OpenTIM() */
s32 func_800553F0(u32 *tims) {
    D_8008FFF0 = tims;
    return 0;
}

/* ReadTIM(): the next TIM, or 0 */
TIM_IMAGE *func_800553FC(TIM_IMAGE *image) {
    u32 *tim = D_8008FFF0;
    s32 mode;

    if (tim == 0) {
        return 0;
    }
    if (tim[0] != 0x10) {
        return 0;
    }
    mode = tim[1] & 3;
    tim += 2;
    image->mode = mode;
    switch (mode) {
    case 0:
    case 1:
        image->crect = (RECT *) &tim[1];
        image->caddr = &tim[3];
        tim += tim[0] / 4;
        image->prect = (RECT *) &tim[1];
        image->paddr = &tim[3];
        tim += tim[0] / 4;
        break;
    case 2:
        image->prect = (RECT *) &tim[1];
        image->crect = 0;
        image->caddr = 0;
        image->paddr = &tim[3];
        tim += tim[0] / 4;
        break;
    default:
        return 0;
    }
    D_8008FFF0 = tim;
    return image;
}

/* loads count TIMs; returns how many had pixels */
s32 func_800554C4(u32 *tims, s32 count) {
    TIM_IMAGE buffer;
    TIM_IMAGE *image;
    s32 loaded = 0;

    if (func_800553F0(tims) != 0) {
        return 0;
    }
    do {
        image = func_800553FC(&buffer);
        if (image == 0) {
            return loaded;
        }
        if (image->caddr != 0) {
            DrawSync(0);
            LoadImage(image->crect, image->caddr);
        }
        if (image->paddr != 0) {
            DrawSync(0);
            LoadImage(image->prect, image->paddr);
            loaded++;
        }
    } while (--count != 0);
    DrawSync(0);
    return loaded;
}

void func_80055584(void) {
    CdControl(0, 0, 0);
    CdRead(0, 0, 0);
    CdReadSync(1, 0);
}

/* Loads a file, however long that takes: waits for the disc when it is taken
   out, starts again after an error.  Returns 0 if there is no such file or it
   is larger than room. */
void *func_800555C8(LoadFile *file, void *buffer, s32 room, s32 a3) {
    s32 size, bytes, status, ok;
    s32 inits, retries;
    s32 noDisc, reading, started;
    u32 frames, tries;
    u8 *end;

    size = func_80055390(file);
    if (size == 0) {
        return 0;
    }
    bytes = (size / 2048 + 1) * 2048;
    if (room < bytes) {
        return 0;
    }
    retries = 5;
    inits = 5;
    noDisc = 0;
    reading = 0;
    frames = 0;
    end = (u8 *) buffer + bytes;
    end += 8;
    started = 0;
    for (;;) {
    again:
        status = CdDiskReady(1);
        if (status == CdlStatShellOpen) {
            if (noDisc == 0) {
                func_800706D8(D_8008FFDC[MESSAGE_NO_DISC], (u32 *) end, 0x7F08, 0, 0);
            }
            noDisc = 1;
        } else if (status == CdlComplete) {
            if (noDisc) {
                D_800903BC = 1;
                func_800706D8(D_8008FFDC[MESSAGE_SCANNING], (u32 *) end, 0x7F7F08, 0, 0);
                reading = 0;
                noDisc = 0;
                func_8004BB10();
                func_800706D8(D_8008FFDC[MESSAGE_LOADING], (u32 *) end, 0x7F0008, 0, 0);
            }
            if (reading == 0) {
                started = 1;
                frames = 0;
                tries = 0;
                do {
                    ok = CdControl(CdlSetloc, (u8 *) &file->file.pos, 0);
                    if (ok == 0) {
                        tries++;
                        if (tries >= 5) {
                            break;
                        }
                    }
                    if (CdDiskReady(1) == CdlStatShellOpen) {
                        goto again;
                    }
                } while (ok == 0);
                if (ok == 0) {
                    goto again;
                }
                tries = 0;
                do {
                    ok = CdRead(bytes / 2048, buffer, CdlModeSpeed);
                    if (ok == 0) {
                        tries++;
                        if (tries >= 5) {
                            break;
                        }
                    }
                    if (CdDiskReady(1) == CdlStatShellOpen) {
                        goto again;
                    }
                } while (ok == 0);
                if (ok == 0) {
                    goto again;
                }
                reading = 1;
            } else {
                s32 left = CdReadSync(1, 0);

                if (left == 0) {
                    break;
                }
                if (left < 0) {
                    reading = 0;
                    retries--;
                    if (retries == 0) {
                        retries = 5;
                        inits--;
                        if (inits == 0) {
                            CdInit();
                            func_800706D8(D_8008FFDC[MESSAGE_ERROR], (u32 *) end, 0x7F08, 0, 0);
                            inits = 5;
                        } else {
                            func_800706D8(D_8008FFDC[MESSAGE_RETRY], (u32 *) end, 0x7F7F08, 0, 0);
                        }
                    }
                }
            }
        } else {
            if (noDisc) {
                func_800706D8(D_8008FFDC[MESSAGE_SCANNING], (u32 *) end, 0x7F7F08, 0, 0);
            }
            frames++;
            VSync(0);
            if (frames > 720) {
                if (started == 0) {
                    frames = 0;
                    tries = 0;
                    do {
                        ok = CdControl(CdlSetloc, (u8 *) &file->file.pos, 0);
                        if (ok == 0) {
                            tries++;
                            if (tries >= 5) {
                                break;
                            }
                        }
                        if (CdDiskReady(1) == CdlStatShellOpen) {
                            goto again;
                        }
                    } while (ok == 0);
                    if (ok != 0) {
                        tries = 0;
                        do {
                            ok = CdRead(bytes / 2048, buffer, CdlModeSpeed);
                            if (ok == 0) {
                                tries++;
                                if (tries >= 5) {
                                    break;
                                }
                            }
                            if (CdDiskReady(1) == CdlStatShellOpen) {
                                goto again;
                            }
                        } while (ok == 0);
                        if (ok != 0) {
                            reading = 1;
                        }
                    }
                    started = 1;
                    func_800706D8(D_8008FFDC[MESSAGE_RETRY], (u32 *) end, 0x7F7F08, 0, 0);
                }
                if (frames > 1800) {
                    CdInit();
                    reading = 0;
                    frames = 0;
                    func_800706D8(D_8008FFDC[MESSAGE_ERROR], (u32 *) end, 0x7F08, 0, 0);
                }
            }
        }
    }
    end = (u8 *) buffer + size;
    end[0] = 0;
    end[1] = 0xFF;
    if (file->kind == 2) {
        return buffer;
    }
    return (void *) 1;
}

s32 func_80055A10(Tmd *tmd) {
    return tmd->objectCount;
}

/* makes a model larger or smaller, 0x100 the size it has */
void func_80055A1C(Tmd *tmd, s32 scale, s32 index) {
    TmdObject *object = tmd->objects;

    if (index < tmd->objectCount) {
        SVECTOR *v;
        s32 i, count, value;

        object += index;
        v = TMD_AT(SVECTOR, object->vertices);
        count = object->vertexCount;
        value = object->scale * scale;
        value >>= 8;
        object->scale = value;
        for (i = 0; i < count; i++, v++) {
            value = v->vx;
            value *= scale;
            value >>= 8;
            v->vx = value;
            value = v->vy;
            value *= scale;
            value >>= 8;
            v->vy = value;
            value = v->vz;
            value *= scale;
            value >>= 8;
            v->vz = value;
        }
    }
}

/* moves a model's points so that their middle is at 0 */
void func_80055AD8(Tmd *tmd, s32 index) {
    TmdObject *object = tmd->objects;

    if (index < tmd->objectCount) {
        SVECTOR *first, *v;
        s32 i, count;
        s32 maxX, maxY, maxZ, minX, minY, minZ;

        object += index;
        v = TMD_AT(SVECTOR, object->vertices);
        count = object->vertexCount;
        first = v;
        if (count != 0) {
            minX = maxX = v->vx;
            minY = maxY = v->vy;
            minZ = maxZ = v->vz;
            v++;
            for (i = 1; i < count; i++, v++) {
                if (v->vx > maxX) {
                    maxX = v->vx;
                }
                if (v->vx < minX) {
                    minX = v->vx;
                }
                if (v->vy > maxY) {
                    maxY = v->vy;
                }
                if (v->vy < minY) {
                    minY = v->vy;
                }
                if (v->vz > maxZ) {
                    maxZ = v->vz;
                }
                if (v->vz < minZ) {
                    minZ = v->vz;
                }
            }
            maxX += minX;
            maxX >>= 1;
            maxY += minY;
            maxY >>= 1;
            maxZ += minZ;
            maxZ >>= 1;
            v = first;
            for (i = 0; i < count; i++, v++) {
                v->vx -= maxX;
                v->vy -= maxY;
                v->vz -= maxZ;
            }
        }
    }
}

/* where a node of those lists can be: a pointer is its first member */
#ifdef TARGET_PC
#define FACE_NODE(p) ((TmdFaceNode *) (((uintptr_t) (p) + sizeof(void *) - 1) & ~(sizeof(void *) - 1)))
#else
#define FACE_NODE(p) (p)
#endif

/* Prepares a TMD: its offsets become pointers, the faces' numbers of normals
   and points are multiplied by 8, and each object's faces are sorted by kind.
   The buffer has the lists of an object while that goes on. */
void func_80055C2C(Tmd *tmd, void *buffer) {
    TmdFaceList lists[TMD_KINDS];
    TmdObject *object = tmd->objects;
    s32 objects = tmd->objectCount;
    u8 *base = (u8 *) tmd->objects;

    do {
        TmdFace *face;
        s32 faces;

        object->scale = 0x100;
        face = (TmdFace *) (base + (uintptr_t) object->normals);
        object->normals = TMD_ADDR((SVECTOR *) face);
        face = (TmdFace *) (base + (uintptr_t) object->vertices);
        object->vertices = TMD_ADDR((SVECTOR *) face);
        face = (TmdFace *) (base + (uintptr_t) object->primitives);
        object->primitives = TMD_ADDR(face);
        faces = object->primitiveCount;
        if (faces != 0) {
            TmdFaceNode *node = FACE_NODE(buffer);
            TmdFace *sorted;
            TmdFaceList *group;
            s32 kind, kinds, i, words;

            {
                s32 left = sizeof(lists) / 4;
                s32 *clear = (s32 *) lists;

                do {
                    *clear++ = 0;
                } while (--left != 0);
            }
            sorted = face;
            kind = 0;
            do {
                s32 head = face->head.word;
                s32 mode = head >> 24;

                switch (mode & 0xE0) {
                case 0x20:
                    switch (mode & 0x1D) {
                    case 0x19:
                        kind = 0xB;
                        face->ng4.v[0] <<= 3;
                        face->ng4.v[1] <<= 3;
                        face->ng4.v[2] <<= 3;
                        face->ng4.v[3] <<= 3;
                        break;
                    case 0x11:
                        kind = 0xA;
                        face->ng3.v[0] <<= 3;
                        face->ng3.v[1] <<= 3;
                        face->ng3.v[2] <<= 3;
                        break;
                    case 0x9:
                        kind = 0x9;
                        face->nf4.v[0] <<= 3;
                        face->nf4.v[1] <<= 3;
                        face->nf4.v[2] <<= 3;
                        face->nf4.v[3] <<= 3;
                        break;
                    case 0x1:
                        kind = 0x8;
                        face->nf3.v[0] <<= 3;
                        face->nf3.v[1] <<= 3;
                        face->nf3.v[2] <<= 3;
                        break;
                    case 0x1D:
                        kind = 0xF;
                        face->ngt4.color[0].cd = mode & ~1;
                        face->ngt4.v[0] <<= 3;
                        face->ngt4.v[1] <<= 3;
                        face->ngt4.v[2] <<= 3;
                        face->ngt4.v[3] <<= 3;
                        break;
                    case 0x15:
                        kind = 0xE;
                        face->ngt3.color[0].cd = mode & ~1;
                        face->ngt3.v[0] <<= 3;
                        face->ngt3.v[1] <<= 3;
                        face->ngt3.v[2] <<= 3;
                        break;
                    case 0xD:
                        kind = 0xD;
                        face->nft4.color.cd = mode & ~1;
                        face->nft4.v[0] <<= 3;
                        face->nft4.v[1] <<= 3;
                        face->nft4.v[2] <<= 3;
                        face->nft4.v[3] <<= 3;
                        break;
                    case 0x5:
                        kind = 0xC;
                        face->nft3.color.cd = mode & ~1;
                        face->nft3.v[0] <<= 3;
                        face->nft3.v[1] <<= 3;
                        face->nft3.v[2] <<= 3;
                        break;
                    case 0x4:
                        kind = 0x14;
                        face->ft3.n <<= 3;
                        face->ft3.v[0] <<= 3;
                        face->ft3.v[1] <<= 3;
                        face->ft3.v[2] <<= 3;
                        break;
                    case 0xC:
                        kind = 0x15;
                        face->ft4.n <<= 3;
                        face->ft4.v[0] <<= 3;
                        face->ft4.v[1] <<= 3;
                        face->ft4.v[2] <<= 3;
                        face->ft4.v[3] <<= 3;
                        break;
                    case 0x0:
                        if (head & 0x40000) {
                            kind = 0x12;
                            face->f3c3.n <<= 3;
                            face->f3c3.v[0] <<= 3;
                            face->f3c3.v[1] <<= 3;
                            face->f3c3.v[2] <<= 3;
                        } else {
                            kind = 0x10;
                            face->f3.n <<= 3;
                            face->f3.v[0] <<= 3;
                            face->f3.v[1] <<= 3;
                            face->f3.v[2] <<= 3;
                        }
                        break;
                    case 0x8:
                        if (head & 0x40000) {
                            kind = 0x13;
                            face->f4c4.n <<= 3;
                            face->f4c4.v[0] <<= 3;
                            face->f4c4.v[1] <<= 3;
                            face->f4c4.v[2] <<= 3;
                            face->f4c4.v[3] <<= 3;
                        } else {
                            kind = 0x11;
                            face->f4.n <<= 3;
                            face->f4.v[0] <<= 3;
                            face->f4.v[1] <<= 3;
                            face->f4.v[2] <<= 3;
                            face->f4.v[3] <<= 3;
                        }
                        break;
                    case 0x10:
                        if (head & 0x40000) {
                            kind = 0x1A;
                            face->g3c3.corner[0].n <<= 3;
                            face->g3c3.corner[1].n <<= 3;
                            face->g3c3.corner[2].n <<= 3;
                            face->g3c3.corner[0].v <<= 3;
                            face->g3c3.corner[1].v <<= 3;
                            face->g3c3.corner[2].v <<= 3;
                        } else {
                            kind = 0x18;
                            face->g3.corner[0].n <<= 3;
                            face->g3.corner[1].n <<= 3;
                            face->g3.corner[2].n <<= 3;
                            face->g3.corner[0].v <<= 3;
                            face->g3.corner[1].v <<= 3;
                            face->g3.corner[2].v <<= 3;
                        }
                        break;
                    case 0x18:
                        if (head & 0x40000) {
                            kind = 0x1B;
                            face->g4c4.corner[0].n <<= 3;
                            face->g4c4.corner[1].n <<= 3;
                            face->g4c4.corner[2].n <<= 3;
                            face->g4c4.corner[3].n <<= 3;
                            face->g4c4.corner[0].v <<= 3;
                            face->g4c4.corner[1].v <<= 3;
                            face->g4c4.corner[2].v <<= 3;
                            face->g4c4.corner[3].v <<= 3;
                        } else {
                            kind = 0x19;
                            face->g4.corner[0].v <<= 3;
                            face->g4.corner[1].v <<= 3;
                            face->g4.corner[2].v <<= 3;
                            face->g4.corner[3].v <<= 3;
                            face->g4.corner[0].n <<= 3;
                            face->g4.corner[1].n <<= 3;
                            face->g4.corner[2].n <<= 3;
                            face->g4.corner[3].n <<= 3;
                        }
                        break;
                    case 0x1C:
                        kind = 0x1D;
                        face->gt4.corner[0].v <<= 3;
                        face->gt4.corner[1].v <<= 3;
                        face->gt4.corner[2].v <<= 3;
                        face->gt4.corner[3].v <<= 3;
                        face->gt4.corner[0].n <<= 3;
                        face->gt4.corner[1].n <<= 3;
                        face->gt4.corner[2].n <<= 3;
                        face->gt4.corner[3].n <<= 3;
                        break;
                    case 0x14:
                        kind = 0x1C;
                        face->gt3.corner[0].v <<= 3;
                        face->gt3.corner[1].v <<= 3;
                        face->gt3.corner[2].v <<= 3;
                        face->gt3.corner[0].n <<= 3;
                        face->gt3.corner[1].n <<= 3;
                        face->gt3.corner[2].n <<= 3;
                        break;
                    }
                    break;
                case 0x40:
                    switch (mode & 0x1C) {
                    case 0x10:
                        kind = 0x4;
                        face->lineG2.v[0] <<= 3;
                        face->lineG2.v[1] <<= 3;
                        break;
                    case 0x18:
                        kind = 0x5;
                        face->lineG3.v[0] <<= 3;
                        face->lineG3.v[1] <<= 3;
                        face->lineG3.v[2] <<= 3;
                        break;
                    case 0x1C:
                        kind = 0x6;
                        face->lineG4.v[0] <<= 3;
                        face->lineG4.v[1] <<= 3;
                        face->lineG4.v[2] <<= 3;
                        face->lineG4.v[3] <<= 3;
                        break;
                    case 0x0:
                        kind = 0x1;
                        face->line2.v[0] <<= 3;
                        face->line2.v[1] <<= 3;
                        break;
                    case 0x8:
                        kind = 0x2;
                        face->line3.v[0] <<= 3;
                        face->line3.v[1] <<= 3;
                        face->line3.v[2] <<= 3;
                        break;
                    case 0xC:
                        kind = 0x3;
                        face->line4.v[0] <<= 3;
                        face->line4.v[1] <<= 3;
                        face->line4.v[2] <<= 3;
                        face->line4.v[3] <<= 3;
                        break;
                    }
                    break;
                case 0x80:
                    switch (mode & 0x1D) {
                    case 0x5:
                        kind = 0x20;
                        face->ft3c1.n <<= 3;
                        face->ft3c1.v[0] <<= 3;
                        face->ft3c1.v[1] <<= 3;
                        face->ft3c1.v[2] <<= 3;
                        break;
                    case 0xD:
                        kind = 0x21;
                        face->ft4c1.n <<= 3;
                        face->ft4c1.v[0] <<= 3;
                        face->ft4c1.v[1] <<= 3;
                        face->ft4c1.v[2] <<= 3;
                        face->ft4c1.v[3] <<= 3;
                        break;
                    case 0x4:
                        kind = 0x22;
                        face->gt3c1.corner[0].n <<= 3;
                        face->gt3c1.corner[1].n <<= 3;
                        face->gt3c1.corner[2].n <<= 3;
                        face->gt3c1.corner[0].v <<= 3;
                        face->gt3c1.corner[1].v <<= 3;
                        face->gt3c1.corner[2].v <<= 3;
                        break;
                    case 0xC:
                        kind = 0x23;
                        face->gt4c1.corner[0].n <<= 3;
                        face->gt4c1.corner[1].n <<= 3;
                        face->gt4c1.corner[2].n <<= 3;
                        face->gt4c1.corner[3].n <<= 3;
                        face->gt4c1.corner[0].v <<= 3;
                        face->gt4c1.corner[1].v <<= 3;
                        face->gt4c1.corner[2].v <<= 3;
                        face->gt4c1.corner[3].v <<= 3;
                        break;
                    case 0x15:
                        kind = 0x16;
                        face->ft3c3.n <<= 3;
                        face->ft3c3.v[0] <<= 3;
                        face->ft3c3.v[1] <<= 3;
                        face->ft3c3.v[2] <<= 3;
                        break;
                    case 0x1D:
                        kind = 0x17;
                        face->ft4c4.n <<= 3;
                        face->ft4c4.v[0] <<= 3;
                        face->ft4c4.v[1] <<= 3;
                        face->ft4c4.v[2] <<= 3;
                        face->ft4c4.v[3] <<= 3;
                        break;
                    case 0x14:
                        kind = 0x1E;
                        face->gt3c3.corner[0].n <<= 3;
                        face->gt3c3.corner[1].n <<= 3;
                        face->gt3c3.corner[2].n <<= 3;
                        face->gt3c3.corner[0].v <<= 3;
                        face->gt3c3.corner[1].v <<= 3;
                        face->gt3c3.corner[2].v <<= 3;
                        break;
                    case 0x1C:
                        kind = 0x1F;
                        face->gt4c4.corner[0].n <<= 3;
                        face->gt4c4.corner[1].n <<= 3;
                        face->gt4c4.corner[2].n <<= 3;
                        face->gt4c4.corner[3].n <<= 3;
                        face->gt4c4.corner[0].v <<= 3;
                        face->gt4c4.corner[1].v <<= 3;
                        face->gt4c4.corner[2].v <<= 3;
                        face->gt4c4.corner[3].v <<= 3;
                        break;
                    case 0x11:
                        kind = 0x12;
                        face->f3c3.n <<= 3;
                        face->f3c3.v[0] <<= 3;
                        face->f3c3.v[1] <<= 3;
                        face->f3c3.v[2] <<= 3;
                        break;
                    case 0x19:
                        kind = 0x13;
                        face->f4c4.n <<= 3;
                        face->f4c4.v[0] <<= 3;
                        face->f4c4.v[1] <<= 3;
                        face->f4c4.v[2] <<= 3;
                        face->f4c4.v[3] <<= 3;
                        break;
                    case 0x10:
                        kind = 0x1A;
                        face->g3c3.corner[0].n <<= 3;
                        face->g3c3.corner[1].n <<= 3;
                        face->g3c3.corner[2].n <<= 3;
                        face->g3c3.corner[0].v <<= 3;
                        face->g3c3.corner[1].v <<= 3;
                        face->g3c3.corner[2].v <<= 3;
                        break;
                    case 0x18:
                        kind = 0x1B;
                        face->g4c4.corner[0].n <<= 3;
                        face->g4c4.corner[1].n <<= 3;
                        face->g4c4.corner[2].n <<= 3;
                        face->g4c4.corner[3].n <<= 3;
                        face->g4c4.corner[0].v <<= 3;
                        face->g4c4.corner[1].v <<= 3;
                        face->g4c4.corner[2].v <<= 3;
                        face->g4c4.corner[3].v <<= 3;
                        break;
                    }
                    break;
                case 0x60:
                    break;
                case 0xA0:
                    kind = 7;
                    face->sprite.v <<= 3;
                    break;
                }
                if (kind != 0) {
                    TmdFaceList *list = &lists[kind];
                    s32 left;
                    u32 *from, *to;

                    words = (head >> 8) & 0xFF;
                    words++;
                    left = words;
                    node->next = list->first;
                    to = node->face.words;
                    from = face->words;
                    list->first = node;
                    list->count++;
                    while (left != 0) {
                        *to++ = *from++;
                        left--;
                    }
#ifdef TARGET_PC
                    node = FACE_NODE(&node->face.words[words]);
#else
                    node = (TmdFaceNode *) ((u32 *) node + (words + 1));
#endif
                }
                face = (TmdFace *) ((u32 *) face + (((head >> 8) & 0xFF) + 1));
            } while (--faces != 0);
            for (group = lists, i = 0, kinds = 0; i < TMD_KINDS; i++, group++) {
                if (group->count != 0) {
                    s32 count;

                    kinds++;
                    count = group->count;
                    node = group->first;
                    words = node->face.head.b.words;
                    words++;
                    for (;; count--) {
                        s32 left;
                        u32 word;
                        u32 *from, *to;

                        if (count <= 0) {
                            break;
                        }
                        left = words - 1;
                        to = &sorted->words[1];
                        from = &node->face.words[1];
                        while (left != 0) {
                            *to++ = *from++;
                            left--;
                        }
                        word = node->face.words[0];
                        left = i;
                        if ((word >> 24) & 2) {
                            left += 0x80;
                        }
                        left <<= 16;
                        word &= 0xFF0000;
                        word <<= 8;
                        word |= left;
                        word += count;
                        sorted->words[0] = word;
                        sorted = (TmdFace *) ((u32 *) sorted + words);
                        node = node->next;
                    }
                }
            }
            object->primitiveCount = kinds;
        }
        object++;
    } while (--objects != 0);
}

/* SetDefDrawEnv(), but it clears the background */
DRAWENV *func_8005663C(DRAWENV *env, s32 x, s32 y, s32 w, s32 h) {
    env->clip.x = x;
    env->clip.y = y;
    env->clip.w = w;
    env->clip.h = h;
    env->ofs[0] = x;
    env->ofs[1] = y;
    env->tw.x = 0;
    env->tw.y = 0;
    env->tw.w = 0;
    env->tw.h = 0;
    env->tpage = 0;
    env->dtd = 1;
    env->dfe = 1;
    env->isbg = 1;
    env->r0 = 0;
    env->g0 = 0;
    env->b0 = 0;
    return env;
}

/* SetDefDispEnv(), but the screen is 256 by 240 (eu: 256) */
DISPENV *func_80056690(DISPENV *env, s32 x, s32 y, s32 w, s32 h) {
    env->disp.x = x;
    env->disp.y = y;
    env->disp.w = w;
    env->disp.h = h;
    env->screen.x = 0;
    env->screen.y = 0;
    env->screen.w = 256;
#if VERSION_EU
    env->screen.h = 256;
#else
    env->screen.h = 240;
#endif
    env->isinter = 0;
    env->isrgb24 = 0;
    env->pad0 = 0;
    env->pad1 = 0;
    return env;
    return env;
}

/* rsin() */
s32 func_800566D4(s32 angle) {
    return ((RSinCos *) D_80085D9C)[angle & 0xFFF].sin;
}

/* rcos() */
s32 func_800566F0(s32 angle) {
    return ((RSinCos *) D_80085D9C)[angle & 0xFFF].cos;
}

/* ratan2(), 0 to 0x1000 */
s32 func_8005670C(s32 y, s32 x) {
    u32 absY, absX;
    s32 angle;

    if (y >= 0) {
        absY = y;
    } else {
        absY = -y;
    }
    if (x >= 0) {
        absX = x;
    } else {
        absX = -x;
    }
    if (absY != absX) {
        if (absX < absY) {
            angle = 0x400 - D_800834E0[(absX << 10) / absY];
        } else {
            angle = D_800834E0[(absY << 10) / absX];
        }
    } else {
        angle = 0x200;
    }
    if (x < 0) {
        angle = 0x800 - angle;
    }
    if (y < 0) {
        angle = 0x1000 - angle;
    }
    return angle;
}

/* sprintf(), but the length it returns has the text's 0 in it */
s32 func_800567AC(char *out, char *format, ...) {
#ifdef TARGET_PC
    va_list args;
    s32 length;

    va_start(args, format);
    length = func_800567DC(out, format, &args);
    va_end(args);
    return length;
#else
    return func_800567DC(out, format, (u32 *) &format);
#endif
}

/* the next argument; the first of the words is the format */
#ifdef TARGET_PC
#define FIRST_ARG
#define NEXT_ARG(type) va_arg(*args, type)
#else
#define FIRST_ARG args++
#define NEXT_ARG(type) ((type) *args++)
#endif

/* The arguments from the format on.  %d %u %x %X %c %s, and %S in capitals; a
   width, 0 before it for zeros, - for the left. */
s32 func_800567DC(char *out, char *format, FormatArgs *args) {
    char buffer[0x40];
    char *start;
    char *digits;
    s32 width, flags, length;
    s32 letters;
    u32 value;
    char c;

    FIRST_ARG;
    start = out;
    do {
        c = *format++;
        if (c == '%') {
            width = 0;
            flags = 0;
            c = *format++;
            if (c == 0) {
                goto done;
            }
            if (c == '-') {
                flags = 2;
                c = *format++;
                if (c == 0) {
                    goto done;
                }
            }
            if (c >= '0' && c <= '9') {
                if (c == '0') {
                    flags |= 1;
                } else {
                    width = c - '0';
                }
                c = *format++;
                while (c != 0) {
                    if (!(c >= '0' && c <= '9')) {
                        break;
                    }
                    width *= 10;
                    width += c - '0';
                    c = *format++;
                }
                if (c == 0) {
                    goto done;
                }
            }
            switch (c) {
            case 'X':
                letters = 'A' - 10;
                goto hex;
            case 'x':
                letters = 'a' - 10;
            hex: {
                u32 rest;
                char *to;
                s32 shown, count, i;
                u32 digit;

                value = NEXT_ARG(u32);
                if (width != 0) {
                    digits = buffer;
                    if (flags & 1) {
                        flags += 3;
                    }
                } else {
                    digits = out;
                }
                rest = value;
                to = digits;
                shown = flags;
                count = 0;
                for (i = 6; i >= 0; i--) {
                    digit = rest >> 28;
                    if (digit >= 10) {
                        digit += letters;
                    } else {
                        digit += '0';
                    }
                    if (digit != '0') {
                        shown |= 1;
                    }
                    if (shown & 1) {
                        *to++ = digit;
                        count++;
                    }
                    rest <<= 4;
                }
                digit = rest >> 28;
                if (digit >= 10) {
                    digit += letters;
                } else {
                    digit += '0';
                }
                *to = digit;
                length = count + 1;
                goto put;
            }
            case 'S': {
                char *from = NEXT_ARG(char *);
                u32 letter;

                if (from != 0) {
                    while ((letter = *from++) != 0) {
                        if (letter >= 'a' && letter <= 'z') {
                            letter &= 0xDF;
                        }
                        *out++ = letter;
                    }
                }
                break;
            }
            case 's': {
                u32 letter;

                digits = NEXT_ARG(char *);
                if (width != 0) {
                    char *end;

                    if (digits == 0) {
                        digits = "";
                    }
                    end = digits;
                    do {
                        letter = *end++;
                    } while (letter != 0);
                    length = end - digits - 1;
                    goto pad;
                }
                if (digits != 0) {
                    while ((letter = *digits++) != 0) {
                        *out++ = letter;
                    }
                }
                break;
            }
            {
                char *to;
                s32 shown, count;
                u32 *powers;
                u32 power, digit;

            case 'u':
                value = NEXT_ARG(u32);
                goto decimal;
            case 'd':
                value = NEXT_ARG(u32);
                if ((s32) value < 0) {
                    *out++ = '-';
                    value = -value;
                }
            decimal:
                digits = out;
                if (width != 0) {
                    if (flags & 1) {
                        flags += 3;
                    }
                    digits = buffer;
                }
                to = digits;
                shown = flags;
                count = 0;
                powers = D_8008FFF4;
                do {
                    power = *powers++;
                    if (value >= power) {
                        shown |= 1;
                        count++;
                        if (value < 10) {
                            digit = value;
                            value = 0;
                        } else {
                            digit = value / power;
                            value = value % power;
                        }
                        *to++ = digit + '0';
                    } else if (shown & 1) {
                        *to++ = '0';
                        count++;
                    }
                } while (power != 1);
                if (!(shown & 1)) {
                    *to = '0';
                    count++;
                }
                length = count;
            }
            put:
                if (width == 0) {
                    out += length;
                    break;
                }
            pad:
                if (width < length) {
                    s32 i = length;
                    char *to = out;
                    char *from = digits;

                    while (i != 0) {
                        *to++ = *from++;
                        i--;
                    }
                    out += length;
                } else if (flags & 2) {
                    s32 i;

                    for (i = 0; i < length; i++) {
                        *out++ = *digits++;
                    }
                    for (; i < width; i++) {
                        *out++ = ' ';
                    }
                } else {
                    s32 i;

                    c = ' ';
                    length = width - length;
                    if (flags & 4) {
                        c = '0';
                    }
                    for (i = 0; i < length; i++) {
                        *out++ = c;
                    }
                    for (; i < width; i++) {
                        *out++ = *digits++;
                    }
                }
                break;
            case 'c': {
                value = NEXT_ARG(u32);
                do {
                    *out++ = value;
                } while (--width >= 0);
                break;
            }
            default:
                out[0] = '%';
                out[1] = c;
                out += 2;
                break;
            }
        } else {
            *out++ = c;
        }
    } while (c != 0);
done:
    return out - start;
}

/* the libraries' messages go nowhere */
s32 printf(char *format, ...) {
    return 0;
}

void puts(char *s) {
}
