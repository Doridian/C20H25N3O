/* C20H25N3O: the settings (docs/PORT.md, "Settings"): a text file of the
   command line's own options, one a line without their dashes ("scale 4",
   "no-wobble", "key CROSS=Space"), # for comments.  A window's run reads
   settings.txt in the user's configuration directory before the command
   line, which so has the last word.  The first run writes one that is all
   comments, so that there is something to edit. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "host.h"

static const char template[] =
    "# C20H25N3O's settings: the command line's options without their dashes,\n"
    "# one a line. Take a line's # off to use it; c20h25n3o --help has them all.\n"
    "\n"
    "#enhanced         # every enhancement: the lines marked + (a line after it changes one)\n"
    "#fullscreen\n"
    "#renderer gl\n"
    "#scale 4          # + the picture's resolution, times the PlayStation's (0: the window's)\n"
    "#msaa 4           # + edges smoothed\n"
    "#perspective      # + textures without the PlayStation's warping\n"
    "#no-wobble        # + corners where they are, not on the nearest pixel\n"
    "#no-dither        # + smooth shades\n"
    "#bilinear         # + textures smoothed\n"
    "#volume 80\n"
    "#mouse-speed 100  # how far the mouse moves the ship, in percent\n"
    "#mouse-invert\n"
    "#key LASER=Space  # what a key is for: the first line for a use replaces its\n"
    "#key LASER=Mouse Left  # keys, more add to them (docs/PORT.md, \"Controls\")\n"
    "#no-rumble\n";

char **host_settings_read(const char *path, int *argc) {
    char *own = NULL;
    char **args = NULL;
    char line[2048];
    int n = 0;
    FILE *f;

    *argc = 0;
    if (!path) {
        own = host_path_in(host_config_dir(), "settings.txt");
        if (!own) {
            return NULL;
        }
    }
    f = fopen(own ? own : path, "r");
    if (!f) {
        if (path) {
            port_fatal("can't read %s\n", path);
        }
        host_make_dirs(own);
        f = fopen(own, "w");
        if (f) {
            fputs(template, f);
            fclose(f);
        }
        free(own);
        return NULL;
    }
    while (fgets(line, sizeof(line), f)) {
        char *p = line + strspn(line, " \t"), *e, *v;

        /* (a comment: a # at the line's start or after a blank) */
        for (e = p; *e && *e != '\n' && *e != '\r'; e++) {
            if (*e == '#' && (e == p || e[-1] == ' ' || e[-1] == '\t')) {
                break;
            }
        }
        while (e > p && (e[-1] == ' ' || e[-1] == '\t')) {
            e--;
        }
        *e = '\0';
        if (!*p) {
            continue;
        }
        v = p + strcspn(p, " \t");
        if (*v) {
            *v++ = '\0';
            v += strspn(v, " \t");
        }
        args = realloc(args, sizeof(*args) * (size_t) (n + 2));
        if (!args || !(args[n] = malloc(strlen(p) + 3))) {
            port_fatal("out of memory\n");
        }
        sprintf(args[n++], "--%s", p);
        if (*v) {
            args[n++] = strdup(v);
        }
    }
    fclose(f);
    free(own);
    *argc = n;
    return args;
}
