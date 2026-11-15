#ifndef DSP_NETWORK_H
#define DSP_NETWORK_H

#include <stddef.h>

#define NETWORK_DEFAULT_PORT 6379

/* Reports operation's error, closes the owned socket, and returns -1; allocates nothing. */
int networkSocketFail(int socketDescriptor, const char *operation);

/* Sends all bytes; returns 0 on success, -1 after reporting failure; caller owns the socket and buffer. */
int networkSendAll(int socketDescriptor, const char *sendBuffer, size_t sendSizeBytes);

#endif
