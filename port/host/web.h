/* C20H25N3O: the page's side of the host (web.c, web_sound.c), in the
   build for a browser (PORT_WEB; docs/PORT.md, "In the browser"). */
#ifndef HOST_WEB_H
#define HOST_WEB_H
#ifdef PORT_WEB

#include <stdint.h>

/* a file the player gave, by the name the page gave it: its handle and
   size, 0: none; and n bytes of it, 0: they aren't there */
int host_web_file_open(const char *path, double *size);
int host_web_file_read(int h, long off, void *buf, int n);
/* the sha1 the page made of track t (web_sum_add), 0: it made none */
int host_web_track_sum(int t, uint8_t sum[20]);

/* the browser's turns until `t` (pace.c's clock, seconds) */
void host_web_sleep_until(double t);
/* one turn, now: the picture made since the last is shown at the next
   refresh; when the last came; and the display's refresh rate, from the
   spacing of the turns, 0 while unknown */
void host_web_turn(void);
double host_web_turn_time(void);
double host_web_display_hz(void);
/* once a frame: a turn at least every 50 ms, so that a game that is behind
   doesn't hold the page */
void host_web_breathe(void);

/* a memory card's file changed: to the browser's storage */
void host_web_cards_written(void);

/* 1 when the browser has let go of the mouse by itself (Escape, another
   window) since the last call */
int host_web_pointer_lost(void);

/* the page's on-screen buttons held, pad 0's or 1's (the PlayStation's bits,
   active high), and whether they have plugged pad 2 in */
uint16_t host_web_touch_buttons(int pad);
int host_web_touch_pad2(void);
/* the motors of the browser's controller `pad` (0, 1), 0 to 1, for a second */
void host_web_rumble(int pad, double strong, double weak);

/* the page's sound: 1 when it plays (else SDL's), and a frame's samples */
int host_web_sound_open(void);
void host_web_sound(const int16_t *samples, int frames);

#endif
#endif /* HOST_WEB_H */
