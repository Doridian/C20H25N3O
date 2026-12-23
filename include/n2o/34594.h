/* looks for files; eu: chooses the language of the messages */
#ifndef N2O_34594_H
#define N2O_34594_H

#include "common.h"
#include "game/shared.h"
#include "psyq/libcd.h"

CdlFILE *func_80055294(CdlFILE *file, char *name);
#if VERSION_EU
void func_80055D88_eu(s32 language);
#endif

extern Shared *D_8008FF80;

#endif /* N2O_34594_H */
