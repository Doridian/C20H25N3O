/* C20H25N3O: a few words over the window's picture (overlay.c). */
#ifndef HOST_OVERLAY_H
#define HOST_OVERLAY_H

#include <stdint.h>

#define OVERLAY_LINES 5
#define OVERLAY_COLUMNS 40
#define OVERLAY_W (OVERLAY_COLUMNS * 6 + 12)
#define OVERLAY_H (OVERLAY_LINES * 10 + 12)

/* these words from now on (NULL or "": none), in lines of 40 at most: what
   is too long for one goes on in the next */
void host_overlay(const char *text);

/* their picture, *w * *h of 0xFFRRGGBB (the same for red and blue), and
   which one it is, a number that changes with it; NULL: there are none */
const uint32_t *host_overlay_picture(int *w, int *h, int *which);
/* where in a window it goes, and how many times larger */
void host_overlay_place(int window_w, int window_h, int w, int h, int *x, int *y, int *scale);

#endif /* HOST_OVERLAY_H */
