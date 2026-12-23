/* C20H25N3O: SHA-1 (FIPS 180-4), for the disc's check (disc.c, zip.c) */
#ifndef HOST_SHA1_H
#define HOST_SHA1_H

#include <stddef.h>
#include <stdint.h>

typedef struct Sha1 {
    uint32_t h[5];
    uint64_t len;
    uint8_t buf[64];
} Sha1;

void sha1_init(Sha1 *s);
void sha1_add(Sha1 *s, const void *data, size_t n);
void sha1_end(Sha1 *s, uint8_t out[20]);

#endif /* HOST_SHA1_H */
