#ifndef DSP_PROTOCOL_H
#define DSP_PROTOCOL_H

/* Encodes a NUL-terminated string; returns a NUL-terminated buffer (caller frees), or NULL if allocation fails. */
char *protocolEncodeString(const char *string);

#endif
