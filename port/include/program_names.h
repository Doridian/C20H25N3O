/* C20H25N3O: before every file of the game's (port/CMakeLists.txt,
   port_program()): the game is three programs, boot, new and n2o, which each
   have a main() and a printf() of their own, and here are linked into one
   with the host's C library.  Each program is compiled with
   -DPORT_PROGRAM=<its name>, and the names more than one of them defines, or
   the host has, become its own: boot_main, new_main, n2o_main.  The C that
   is included keeps the names it has (docs/PORT.md, "The three programs").

   A name missing here is found by the test program_names
   (port/tools/program_names.py). */
#ifndef PORT_PROGRAM
#error "port_program() gives each program's files its name"
#endif

/* the host's headers first, whose own names these are, and which
   include/psyq/libc.h includes */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define PORT_OWN_2(program, name) program##_##name
#define PORT_OWN_1(program, name) PORT_OWN_2(program, name)
#define PORT_OWN(name) PORT_OWN_1(PORT_PROGRAM, name)

#undef printf
#undef puts
#define main PORT_OWN(main)
#define printf PORT_OWN(printf)
#define puts PORT_OWN(puts)

/* each program's own, as its C defines them (LIBC's stubs, which do nothing) */
int printf(char *format, ...);
void puts(char *s);
