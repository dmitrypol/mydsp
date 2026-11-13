#ifndef DSP_PROTOCOL_H
#define DSP_PROTOCOL_H

#include <stdint.h>

/* Encodes a NUL-terminated string; returns a NUL-terminated buffer (caller frees), or NULL if allocation fails. */
char *protocolEncodeString(const char *string);

/* Decodes one complete NUL-terminated string frame; returns a string (caller frees), or NULL on invalid/incomplete input or allocation failure. */
char *protocolDecodeString(const char *encodedFrame);

/* Encodes an integer; returns a NUL-terminated buffer (caller frees), or NULL if allocation fails. */
char *protocolEncodeInteger(int64_t value);

#endif
