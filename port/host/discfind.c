/* C20H25N3O: which disc (docs/PORT.md, "The disc").  The one on the
   command line; else, with a window to come, the one played last (disc.txt
   in the data directory; or, if this program doesn't play that one, its own
   version's last, disc.<v>.txt), else the system's file dialog asks
   (Windows' own, osascript's `choose file` on macOS, zenity or kdialog on
   Linux), or, where there is none of those, a window of the port's own
   takes the file dropped on it.  One that isn't this build's disc is
   refused, with why, and it asks again; in a package, whose programs are
   the two versions', the disc's takes over (beside.c).  Headless, or with --no-dialogs,
   nothing is asked.

   From FutureTankSR's port/host/discfind.c, after Fuse64's and
   DozerEncore's (the same author: NOTICES.md). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"

#define NO_DISC                                                                                                  \
    "no disc: start c20h25n3o with your N2O: Nitrous Oxide disc's image as its argument (the zip, or its " \
    ".cue)\n"

#if defined(PORT_HAVE_SDL) && !defined(PORT_WEB) /* (the page has its own way: port/web/shell.html) */
#define SDL_MAIN_HANDLED
#include <SDL.h>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <commdlg.h>
#else
#include <sys/wait.h>
#endif

#define DISC_NAME "N2O: Nitrous Oxide"
#define PROMPT "Choose your " DISC_NAME " disc image (the zip, or its .cue)"

static void chomp(char *s) {
    size_t n = strlen(s);

    while (n && (s[n - 1] == '\n' || s[n - 1] == '\r')) {
        s[--n] = '\0';
    }
}

/* the system's file dialog: the path picked, malloc'd, or NULL (*none:
   there is no dialog to ask with; else it was cancelled) */
static char *ask(int *none) {
    *none = 0;
#ifdef _WIN32
    {
        char path[MAX_PATH] = "";
        OPENFILENAMEA ofn;

        memset(&ofn, 0, sizeof(ofn));
        ofn.lStructSize = sizeof(ofn);
        ofn.lpstrFilter = "Disc images (*.zip;*.cue)\0*.zip;*.cue\0All files\0*.*\0";
        ofn.lpstrFile = path;
        ofn.nMaxFile = sizeof(path);
        ofn.lpstrTitle = PROMPT;
        ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST | OFN_NOCHANGEDIR;
        return GetOpenFileNameA(&ofn) ? strdup(path) : NULL;
    }
#else
    static const char *const cmds[] = {
#ifdef __APPLE__
        "osascript -e 'POSIX path of (choose file with prompt \"" PROMPT "\")' 2>/dev/null",
#else
        "zenity --file-selection --title='" PROMPT "' "
        "--file-filter='Disc images | *.zip *.cue' --file-filter='All files | *' 2>/dev/null",
        "kdialog --getopenfilename . 'Disc images (*.zip *.cue)' --title '" PROMPT "' 2>/dev/null",
#endif
    };
    size_t i;

    for (i = 0; i < sizeof(cmds) / sizeof(cmds[0]); i++) {
        FILE *p = popen(cmds[i], "r");
        char path[4096] = "";
        int got, rc;

        if (!p) {
            continue;
        }
        got = fgets(path, sizeof(path), p) != NULL;
        rc = pclose(p);
        chomp(path);
        if (got && rc == 0 && *path) {
            return strdup(path);
        }
        if (rc != -1 && WIFEXITED(rc) && WEXITSTATUS(rc) == 1) {
            return NULL; /* (it ran, and was cancelled; 127: not there) */
        }
    }
    *none = 1;
    return NULL;
#endif
}

/* where there is no dialog: a window that takes the file dropped on it,
   what it wants in its title.  NULL: closed, or no window */
static char *drop(void) {
    SDL_Window *w;
    SDL_Event e;
    char *got = NULL;
    int open = 1;

    SDL_SetMainReady();
    if (SDL_InitSubSystem(SDL_INIT_VIDEO) != 0) {
        port_log("no file dialog, and no window either: %s\n", SDL_GetError());
        return NULL;
    }
    SDL_EventState(SDL_DROPFILE, SDL_ENABLE);
    w = SDL_CreateWindow("C20H25N3O: drop your " DISC_NAME " zip or .cue on this window", SDL_WINDOWPOS_CENTERED,
                         SDL_WINDOWPOS_CENTERED, 820, 300, 0);
    while (w && open && !got && SDL_WaitEvent(&e)) {
        if (e.type == SDL_QUIT) {
            open = 0;
        } else if (e.type == SDL_DROPFILE) {
            got = strdup(e.drop.file);
            SDL_free(e.drop.file);
        } else if (e.type == SDL_WINDOWEVENT && e.window.event == SDL_WINDOWEVENT_EXPOSED) {
            SDL_Surface *s = SDL_GetWindowSurface(w);

            if (s) {
                SDL_FillRect(s, NULL, SDL_MapRGB(s->format, 0x20, 0x20, 0x24));
                SDL_UpdateWindowSurface(w);
            }
        }
    }
    if (w) {
        SDL_DestroyWindow(w);
    }
    SDL_QuitSubSystem(SDL_INIT_VIDEO);
    return got;
}

/* why a disc was refused, before it asks again */
static void refuse(void) {
    char msg[2600];

    snprintf(msg, sizeof(msg), "%s.", host_disc_error());
    port_log("%s\n", msg);
    SDL_SetMainReady();
    SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "C20H25N3O", msg, NULL);
}

static void remember_as(const char *name, const char *path) {
    char *kept = host_path_in(host_data_dir(), name);
#ifdef _WIN32
    char *full = _fullpath(NULL, path, 0);
#else
    char *full = realpath(path, NULL);
#endif
    FILE *f;

    if (kept && full) {
        host_make_dirs(kept);
        f = fopen(kept, "w");
        if (f) {
            fprintf(f, "%s\n", full);
            fclose(f);
        }
    }
    free(kept);
    free(full);
}

static const char *const kept_names[] = { "disc.txt", "disc." PORT_VERSION_NAME ".txt" };

static void remember(const char *path) {
    remember_as(kept_names[0], path);
    remember_as(kept_names[1], path);
}

/* the disc of the file `name`, opened: its path, else "" */
static const char *remembered(const char *name, int check) {
    char *kept = host_path_in(host_data_dir(), name);
    FILE *f = kept ? fopen(kept, "r") : NULL;
    static char path[4096];

    *path = '\0';
    free(kept);
    if (!f) {
        return path;
    }
    if (!fgets(path, sizeof(path), f)) {
        *path = '\0';
    }
    fclose(f);
    chomp(path);
    if (!*path) {
        return path;
    }
    if (host_disc_try(path, check)) {
        port_log("the disc played last: %s\n", path);
        return path;
    }
    port_log("the disc played last can't be used: %s\n", host_disc_error());
    return "";
}

/* the disc opened is another version's: that one's program instead (path:
   NULL if the arguments have it) */
static void right_program(const char *path) {
    if (strcmp(port_disc_version(), PORT_VERSION_NAME) != 0) {
        host_hand_over(port_disc_version(), path);
    }
}

void host_disc_find(const char *path, int check) {
    int none = 0;
    size_t i;

    if (path) {
        if (!host_disc_try(path, check)) {
            port_fatal("%s\n", host_disc_error());
        }
        right_program(NULL);
        if (!host_headless) {
            remember(path);
        }
        return;
    }
    if (host_headless) {
        port_fatal(NO_DISC);
    }
    for (i = 0; i < sizeof(kept_names) / sizeof(kept_names[0]); i++) {
        const char *last = remembered(kept_names[i], check);

        if (*last) {
            right_program(last);
            return;
        }
    }
    if (host_no_dialogs) {
        port_fatal(NO_DISC);
    }
    for (;;) {
        char *picked = none ? NULL : ask(&none);

        if (none) {
            picked = drop();
        }
        if (!picked) {
            /* (the player closed it: that needs no box) */
            fputs("c20h25n3o: " NO_DISC, stderr);
            exit(1);
        }
        if (host_disc_try(picked, check)) {
            right_program(picked);
            remember(picked);
            free(picked);
            return;
        }
        refuse();
        free(picked);
    }
}

#else

void host_disc_find(const char *path, int check) {
    if (!path) {
        port_fatal(NO_DISC);
    }
    if (!host_disc_try(path, check)) {
        port_fatal("%s\n", host_disc_error());
    }
    if (strcmp(port_disc_version(), PORT_VERSION_NAME) != 0) {
        host_hand_over(port_disc_version(), NULL);
    }
}

#endif
