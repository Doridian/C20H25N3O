/* C20H25N3O: the stand-in for boot: as the game's, it reads NEW.EXE and
   N2O.EXE from the disc in turn and Exec()s them (standin.h); after two
   rounds it ends, which the game's doesn't. */
#include "../standin.h"

static s32 runs = 5;
static struct XF_HDR header;
static char *args[5];

s32 printf(char *format, ...) {
    port_log("boot: %s\n", format);
    return runs;
}

static void load(char *name) {
    CdlFILE file;
    u8 mode = CdlModeSpeed;
    u8 *sector = port_ram(0x80021500);

    CdInit();
    CdControl(CdlSetmode, &mode, NULL);
    if (CdSearchFile(&file, name) == NULL) {
        port_fatal("no %s\n", name);
    }
    CdControl(CdlSetloc, (u8 *) &file.pos, NULL);
    CdRead(1, (u32 *) sector, CdlModeSpeed);
    CdReadSync(0, NULL);
    header = *(struct XF_HDR *) sector;
    CdIntToPos(CdPosToInt(&file.pos) + 1, &file.pos);
    CdControl(CdlSetloc, (u8 *) &file.pos, NULL);
    CdRead((header.exec.t_size + 2047) / 2048, port_ram(header.exec.t_addr), CdlModeSpeed);
    CdReadSync(0, NULL);
}

s32 main(void) {
    s32 r;

    ResetCallback();
    SHARED->rounds = 0;
    while (SHARED->rounds < 2) {
        SHARED->rounds++;
        printf("next");
        load("\\NEW.EXE;1");
        StopCallback();
        EnterCriticalSection();
        r = Exec(&header.exec, 4, args);
        CdReset(0);
        load("\\N2O.EXE;1");
        StopCallback();
        EnterCriticalSection();
        r += Exec(&header.exec, 4, args);
        CdReset(0);
        if (r != 3 || SHARED->from_new != SHARED->rounds * 10 || SHARED->from_n2o != SHARED->rounds * 100) {
            port_fatal("the programs gave back %d, and left %d and %d\n", r, SHARED->from_new, SHARED->from_n2o);
        }
        runs++; /* (boot isn't started again: this stays) */
    }
    return runs == 7 ? 0 : 1;
}
