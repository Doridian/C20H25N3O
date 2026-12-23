/* Psy-Q's controller library (LIBPAD), as the game uses it: our own
   declarations, from the documented interface. */
#ifndef PSYQ_LIBPAD_H
#define PSYQ_LIBPAD_H

#include "common.h"

/* PadGetState's answers */
#define PadStateDiscon 0
#define PadStateFindPad 1
#define PadStateFindCTP1 2
#define PadStateFindCTP2 3
#define PadStateReqInfo 4
#define PadStateExecCmd 5
#define PadStateStable 6

/* PADENTRY.OBJ +0x20 and +0x40: not matched to a name (symbol_addrs). */
void func_80089E00(void);
void func_80089E20(void);

s32 PadGetState(s32 port);
s32 PadInfoMode(s32 port, s32 term, s32 offs);
s32 PadInfoAct(s32 port, s32 acno, s32 term);
s32 PadSetActAlign(s32 port, u8 *data);
void PadSetAct(s32 port, u8 *data, s32 len);
void PadInitDirect(u8 *pad1, u8 *pad2);

#endif /* PSYQ_LIBPAD_H */
