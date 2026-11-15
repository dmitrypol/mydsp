/* Entry point for the DSP server: listens on TCP port 6379 and accepts clients. */

/* Expose POSIX socket APIs while compiling as strict C11. */
#define _POSIX_C_SOURCE 200809L

#include "network.h"
#include "protocol.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define SERVER_READ_BUFFER_SIZE_BYTES 4096
#define SERVER_VERBOSE_FLAG "--verbose"

static int serverVerboseEnabled = 0;

/* Binds the socket to all IPv4 interfaces at NETWORK_DEFAULT_PORT; returns 0 on success, -1 on error. */
static int serverSocketBind(int socketDescriptor)
{
    struct sockaddr_in address;

    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(NETWORK_DEFAULT_PORT);
    return bind(socketDescriptor, (struct sockaddr *)&address, sizeof(address));
}

/* Opens a TCP listener and reports failures; returns its descriptor (caller closes), or -1. */
static int serverListenOpen(void)
{
    int reuseAddressEnabled = 1;
    int listenDescriptor = socket(AF_INET, SOCK_STREAM, 0);

    if (listenDescriptor < 0) {
        perror("socket");
        return -1;
    }
    if (setsockopt(listenDescriptor, SOL_SOCKET, SO_REUSEADDR, &reuseAddressEnabled, sizeof(reuseAddressEnabled)) != 0) {
        return networkSocketFail(listenDescriptor, "setsockopt (SO_REUSEADDR)");
    }
    if (serverSocketBind(listenDescriptor) != 0) {
        return networkSocketFail(listenDescriptor, "bind");
    }
    if (listen(listenDescriptor, SOMAXCONN) != 0) {
        return networkSocketFail(listenDescriptor, "listen");
    }
    return listenDescriptor;
}

/* Enables verbose output when SERVER_VERBOSE_FLAG is passed; returns nothing and allocates nothing. */
static void serverArgsParse(int argc, char **argv)
{
    for (int argIndex = 1; argIndex < argc; argIndex++) {
        if (strcmp(argv[argIndex], SERVER_VERBOSE_FLAG) == 0) {
            serverVerboseEnabled = 1;
        }
    }
}

/* Decodes, optionally logs, and echoes one string; returns 0 or -1; frees decoded and encoded text. */
static int serverFrameProcess(int clientDescriptor, const char *frame)
{
    // decode
    char *decodedString = protocolDecodeString(frame);

    if (decodedString == NULL) {
        return 0;
    }
    // print if verbose
    if (serverVerboseEnabled) {
        fputs(decodedString, stdout);
        fflush(stdout);
    }
    // encode for echo back to client
    char *encodedReply = protocolEncodeString(decodedString);
    free(decodedString);
    if (encodedReply == NULL) {
        return -1;
    }
    // echo it back to the client
    int sendResult = networkSendAll(clientDescriptor, encodedReply, strlen(encodedReply));
    free(encodedReply);
    return sendResult;
}

/* Reads and echoes one string frame per read; closes the socket and returns nothing; owns no allocations. */
static void serverClientServe(int clientDescriptor)
{
    // buffer for incoming socket bytes
    char receivedBytes[SERVER_READ_BUFFER_SIZE_BYTES];

    for (;;) {
        // read from socket into buffer and record count, -1 leaves space for \0
        ssize_t receivedSizeBytes = read(clientDescriptor, receivedBytes, sizeof(receivedBytes) - 1);

        if (receivedSizeBytes <= 0) {
            break;
        }
        // marks end of received bytes so decoder expects null terminated C string
        receivedBytes[receivedSizeBytes] = '\0';
        if (serverFrameProcess(clientDescriptor, receivedBytes) != 0) {
            break;
        }
    }
    close(clientDescriptor);
}

/* Accepts and serves clients one at a time, forever; returns nothing. */
static void serverClientsAccept(int listenDescriptor)
{
    for (;;) {
        int clientDescriptor = accept(listenDescriptor, NULL, NULL);

        if (clientDescriptor >= 0) {
            serverClientServe(clientDescriptor);
        }
    }
}

/* Starts the server; returns EXIT_FAILURE if the port cannot be opened, never returns otherwise. */
int main(int argc, char **argv)
{
    serverArgsParse(argc, argv);
    int listenDescriptor = serverListenOpen();

    if (listenDescriptor < 0) {
        return EXIT_FAILURE;
    }
    printf("DSP server listening on port %d\n", NETWORK_DEFAULT_PORT);
    fflush(stdout);
    serverClientsAccept(listenDescriptor);
    return EXIT_SUCCESS;
}
