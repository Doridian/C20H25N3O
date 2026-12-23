/* C20H25N3O: what port/psyq asks of the host, for a test of the libraries
   that needs none of it: no disc, no card, no pad. */
#include <stdio.h>
#include <stdlib.h>

#include "common.h"
#include "port.h"

uint32_t port_vblanks;
void port_log(const char *fmt, ...) { (void) fmt; }
void port_fatal(const char *fmt, ...) { printf("fatal: %s\n", fmt); exit(1); }
void port_stub(const char *name) { (void) name; }
void port_host_vblank(void) { port_vblanks++; }
#ifndef TEST_CARD /* (test_card.c has its own) */
uint8_t *port_card_image(int slot) { (void) slot; return NULL; }
void port_card_flush(int slot) { (void) slot; }
#endif
uint16_t port_pad_buttons(int port) { (void) port; return 0xFFFF; }
int port_pad_present(int port) { (void) port; return 0; }
int port_pad_analog(int port, uint8_t s[4]) { (void) port; (void) s; return 0; }
void port_pad_motors(int port, int fast, int slow) { (void) port; (void) fast; (void) slow; }
#ifndef TEST_CD /* (test_cd.c has a disc and a clock) */
void port_vsync_hooks(void) {}
int port_disc_tracks(void) { return 0; }
uint32_t port_disc_track_start(int t) { (void) t; return 0; }
uint32_t port_disc_track_end(int t) { (void) t; return 0; }
int port_disc_track_audio(int t) { (void) t; return 0; }
int port_disc_read(uint32_t lba, void *b, uint32_t n) { (void) lba; (void) b; (void) n; return 0; }
int port_disc_read_raw(uint32_t lba, void *b, uint32_t n) { (void) lba; (void) b; (void) n; return 0; }
int port_disc_find(const char *n, uint32_t *l, uint32_t *s) { (void) n; (void) l; (void) s; return 0; }
#endif
