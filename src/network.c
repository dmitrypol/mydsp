/* Shared socket error handling for the DSP client and server. */

#include "network.h"

#include <stdio.h>
#include <unistd.h>

/* Reports operation's error, closes the owned socket, and returns -1; allocates nothing. */
int networkSocketFail(int socketDescriptor, const char *operation)
{
    perror(operation);
    close(socketDescriptor);
    return -1;
}
