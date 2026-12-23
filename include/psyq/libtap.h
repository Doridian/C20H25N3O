/* Psy-Q's multi tap library (LIBTAP), as the game uses it: our own
   declarations, from the library's documented interface. */
#ifndef PSYQ_LIBTAP_H
#define PSYQ_LIBTAP_H

#include "common.h"

void InitTAP(u8 *bufA, s32 lenA, u8 *bufB, s32 lenB);
void StartTAP(void);
void StopTAP(void);
void SendTAP(u8 *sendA, s32 sendLenA, u8 *sendB, s32 sendLenB);

#endif /* PSYQ_LIBTAP_H */
