/* Psy-Q's C library (LIBC/LIBC2's objects linked here), as the game uses
   it: our own declarations of the standard functions.  rand() and srand()
   are among them (N2O.EXE has rand.obj, its seed in .bss), not the BIOS's. */
#ifndef PSYQ_LIBC_H
#define PSYQ_LIBC_H

#include "common.h"

#ifdef TARGET_PC
/* the host's C library, but rand() and srand(): LIBC2's (the game's
   random numbers are the PlayStation's), port/psyq/libc.c */
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#ifdef _WIN32
/* (MinGW's strings.h has no bzero) */
#define bzero(p, n) memset((p), 0, (n))
#endif
#define rand port_psyq_rand
#define srand port_psyq_srand
s32 rand(void);
void srand(u32 seed);
/* (sprintf's formats say %ld for an s32, a long on the PlayStation) */
#undef sprintf
#define sprintf port_sprintf
s32 sprintf(char *buf, const char *fmt, ...);
#else
/* (ANSI's prototype, as strcpy's below: a copy of a constant size is then
   loads and stores) */
void *memcpy(void *dst, const void *src, u32 n);
void *memset(void *dst, s32 c, s32 n);
void bzero(void *p, s32 n);
char *strcat(char *dst, char *src);
s32 strcmp(char *a, char *b);
s32 strncmp(char *a, char *b, s32 n);
/* ANSI's prototype: GCC then knows it as its built-in, and copies a
   literal with loads and stores */
char *strcpy(char *dst, const char *src);
s32 strlen(char *s);
char *strchr(char *s, s32 c);
s32 tolower(s32 c);
s32 rand(void);
void srand(u32 seed);
s32 printf(char *fmt, ...);
void puts(char *s);
s32 setjmp(s32 *env);
s32 sprintf(char *buf, char *fmt, ...);
void exit(s32 status);
/* (a char, as in ctype.h) */
char toupper(char c);
s32 abs(s32 x); /* (GCC's built-in: no call) */

#endif

#endif /* PSYQ_LIBC_H */
