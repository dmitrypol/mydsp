#ifndef DSP_NETWORK_H
#define DSP_NETWORK_H

#define NETWORK_DEFAULT_PORT 6379

/* Reports operation's error, closes the owned socket, and returns -1; allocates nothing. */
int networkSocketFail(int socketDescriptor, const char *operation);

#endif
