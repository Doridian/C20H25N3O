#include "common.h"
#include "game/shared.h"
#include "n2o/34594.h"
#include "n2o/34690.h"
#include "psyq/libc.h"
#include "psyq/libcd.h"

Shared *D_8008FF80 = SHARED_MEM;

/* CdSearchFile(), but first in the files the programs share */
CdlFILE *func_80055294(CdlFILE *file, char *name) {
    Shared *shared = D_8008FF80;
    char *base = name;

    if (shared->filesValid) {
        CdlFILE *entry;
        u32 i, count;

        /* the name without its directories */
        if (name) {
            char *p = name;
            u8 c;

            do {
                c = *p++;
                if (c == '\\') {
                    base = p;
                }
            } while (c);
        }
        entry = shared->files;
        count = shared->fileCount;
        for (i = 0; i < count; i++, entry++) {
            if (strcmp(base, entry->name) == 0) {
                file->pos = entry->pos;
                file->size = entry->size;
                return entry;
            }
        }
        return CdSearchFile(file, name);
    }
    return CdSearchFile(file, name);
}

#if VERSION_EU
/* the messages in a language (D_80091008's order; English is what they are
   from the start) */
void func_80055D88_eu(s32 language) {
    char **texts = 0;

    switch (language) {
    case 1:
        texts = D_80091D2C_eu;
        break;
    case 2:
        texts = D_80091C98_eu;
        break;
    case 3:
        texts = D_80091C2C_eu;
        break;
    case 4:
        texts = D_80091E08_eu;
        break;
    case 5:
        texts = D_80091D90_eu;
        break;
    }
    if (texts != 0) {
        memcpy(D_8008FFDC, texts, sizeof(D_8008FFDC));
    }
}
#endif
