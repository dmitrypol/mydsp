/* Shared socket error handling and complete sends for the DSP client and server. */

#include "network.h"

#include <errno.h>
#include <stdio.h>
#include <sys/socket.h>
#include <unistd.h>

/* Reports operation's error, closes the owned socket, and returns -1; allocates nothing. */
int networkSocketFail(int socketDescriptor, const char *operation)
{
    perror(operation);
    close(socketDescriptor);
    return -1;
}

/* Sends every byte, retrying interrupted sends; returns 0 or -1; allocates nothing and leaves the socket open. */
int networkSendAll(int socketDescriptor, const char *sendBuffer, size_t sendSizeBytes)
{
    size_t sendCursorBytes = 0;

    while (sendCursorBytes < sendSizeBytes) {
        // current place in the buffer of bytes
        const char *remainingBuffer = sendBuffer + sendCursorBytes;
        // how many bytes are left
        size_t remainingSizeBytes = sendSizeBytes - sendCursorBytes;
        // how many bytes call actually sent
        ssize_t sentChunkSizeBytes = send(socketDescriptor, remainingBuffer, remainingSizeBytes, MSG_NOSIGNAL);

        if (sentChunkSizeBytes > 0) {
            // move cursor forward if bytes were sent
            sendCursorBytes += (size_t)sentChunkSizeBytes;
            continue;
        }
        if (sentChunkSizeBytes < 0 && errno == EINTR) {
            // sent returns -1 when fails
            // if sent interrupted by signal -> retry w/o moving cursor
            continue;
        }
        if (sentChunkSizeBytes == 0) {
            // close socket and exit
            errno = EPIPE;
        }
        perror("send");
        return -1;
    }
    return 0;
}
