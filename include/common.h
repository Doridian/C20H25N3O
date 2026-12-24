/* Included first by every C file of the game (docs/DECOMPILING.md). */
#ifndef COMMON_H
#define COMMON_H

/* The R3000A's types: char 8, short 16, int and long 32 bits, pointers
   32 bits; Psy-Q's GCC 2.7.2 has `long long` too (64 bits, in pairs of
   registers). */
typedef signed char s8;
typedef unsigned char u8;
typedef signed short s16;
typedef unsigned short u16;
typedef signed int s32;
typedef unsigned int u32;
typedef signed long long s64;
typedef unsigned long long u64;
/* No FPU: float and double are Psy-Q's software routines. */
typedef float f32;
typedef double f64;

#ifndef NULL
#define NULL ((void *) 0)
#endif

/* An integer as wide as a pointer, for the arithmetic the game does on
   addresses (alignment, distances): u32 on the PlayStation (the same type,
   so the same code), the host's uintptr_t on the port, where a pointer
   may not fit in 32 bits.  intptr_t for the same where it is signed. */
#ifdef TARGET_PC
#include <stdint.h>
#else
typedef u32 uintptr_t;
typedef s32 intptr_t;
#endif

/* What the game names by its address rather than by a variable, below the
   programs or where one is loaded (docs/LAYOUT.md, "Memory outside the
   programs").  The port keeps the PlayStation's 2 MB for it, which the
   programs' own variables aren't in (port/gpu/libgpu.c); RAM_ADDR() is a
   pointer into it as the PlayStation's address. */
#ifdef TARGET_PC
extern u64 port_memory[0x200000 / 8];
#define RAM_PTR(type, addr) ((type *) ((u8 *) port_memory + ((addr) & 0x1FFFFF)))
#define RAM_ADDR(p) (0x80000000 | (u32) ((u8 *) (p) - (u8 *) port_memory))
#else
#define RAM_PTR(type, addr) ((type *) (addr))
#endif

/* In a loop that waits for what an interrupt changes: the port has none, and
   lets the next vertical blank come there (docs/PORT.md, "Loading"). */
#ifdef TARGET_PC
void port_idle(void);
#else
#define port_idle()
#endif

#ifdef TARGET_PC
/* What a variable has that the original reads without having set it: 0, as
   nothing of it is seen on the console; while the port follows an emulator,
   what the stack had there. It goes to the word at `to`, and is in it at the
   frame's next list. */
s32 port_unset(const void *to);
#endif

/* The version being built: exactly one is 1.  The C is us's; eu's
   differences are `#if VERSION_EU` (docs/DECOMPILING.md). */
#ifndef VERSION_US
#define VERSION_US 0
#endif
#ifndef VERSION_EU
#define VERSION_EU 0
#endif
#if VERSION_US + VERSION_EU != 1
#error "build with -DVERSION_US=1 or -DVERSION_EU=1"
#endif

/* A function still in asm: splat writes asm/<prog>/nonmatchings/<object>/<name>.s
   for each one a C file names here.  GCC 2.7.2 at -G8 puts every function
   after the file's data and after top-level asm, so each is wrapped in a
   function maspsx drops, keeping only the `# maspsx-keep` lines in place
   (tools/maspsx's README, "INCLUDE_ASM reordering workaround hack"). */
#if !defined(M2CTX) && !defined(PERMUTER) && !defined(TARGET_PC)
#define INCLUDE_ASM(FOLDER, NAME) \
    void __maspsx_include_asm_hack_##NAME(void) { \
        __asm__( \
            ".text # maspsx-keep\n" \
            "\t.align\t2 # maspsx-keep\n" \
            "\t.set noreorder # maspsx-keep\n" \
            "\t.set noat # maspsx-keep\n" \
            ".include \"" FOLDER "/" #NAME ".s\" # maspsx-keep\n" \
            "\t.set reorder # maspsx-keep\n" \
            "\t.set at # maspsx-keep\n" \
        ); \
    }
/* Read-only data of an object that no function of it refers to (its .data
   does: strings, mostly), while the object isn't C whole; in its place among
   the functions, as splat orders them. */
#define INCLUDE_RODATA(FOLDER, NAME) \
    void __maspsx_include_asm_hack_##NAME(void) { \
        __asm__( \
            ".include \"" FOLDER "/" #NAME ".s\" # maspsx-keep\n" \
            "\t.text # maspsx-keep\n" \
        ); \
    }
/* Data of an object that is no source code (a packed picture), in its place
   among the C's: `make extract` writes the FILE, as config/<prog>/bins.txt
   says.  Declare it as well: `extern u32 NAME[];`. */
#define INCLUDE_BIN(FILE, NAME) \
    void __maspsx_include_asm_hack_##NAME(void) { \
        __asm__(BIN_ASM(".data", FILE, NAME) "\t.text # maspsx-keep\n"); \
    }
/* The same for n2o, compiled with $gp's small data: GCC puts the functions
   after all the data there, this one's asm too, so it stands outside.
   SECTION is ".sdata" for 128 bytes or less, else ".data". */
#define INCLUDE_BIN_GP(SECTION, FILE, NAME) \
    __asm__(BIN_ASM(SECTION, FILE, NAME) "\t.previous # maspsx-keep\n");
#define BIN_ASM(SECTION, FILE, NAME) \
    ".section " SECTION " # maspsx-keep\n" \
    "\t.align\t2 # maspsx-keep\n" \
    "\t.globl " #NAME " # maspsx-keep\n" \
    "\t.type " #NAME ", @object # maspsx-keep\n" \
    #NAME ": # maspsx-keep\n" \
    "\t.incbin \"" FILE "\" # maspsx-keep\n"
#else
#define INCLUDE_ASM(FOLDER, NAME)
#define INCLUDE_RODATA(FOLDER, NAME)
#define INCLUDE_BIN(FILE, NAME)
#define INCLUDE_BIN_GP(SECTION, FILE, NAME)
#endif

#define ARRAY_COUNT(a) (sizeof(a) / sizeof((a)[0]))

/* After every struct of the game's: fails to compile if a field moved.
   The sizes are the PlayStation's, with 4-byte pointers: the port
   (TARGET_PC) doesn't check them. */
#if defined(TARGET_PC)
#define SIZE_CHECK(type, size) typedef char SIZE_CHECK_##type[1]
#else
#define SIZE_CHECK(type, size) \
    typedef char SIZE_CHECK_##type[(sizeof(type) == (size)) ? 1 : -1]
#endif

/* A symbol's name in an asm label (`__asm__(ASM_NAME("D_8008E6AC"))`): the
   C's name as the object file has it, which on macOS (Mach-O) begins with
   an underscore. */
#if defined(TARGET_PC)
#define ASM_NAME_STR_(x) #x
#define ASM_NAME_STR(x) ASM_NAME_STR_(x)
#define ASM_NAME(name) ASM_NAME_STR(__USER_LABEL_PREFIX__) name
#else
#define ASM_NAME(name) name
#endif

#endif /* COMMON_H */
