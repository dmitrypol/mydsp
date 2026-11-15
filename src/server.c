/* Entry point for the DSP server: listens on a configurable TCP port and accepts clients. */

/* Expose POSIX socket APIs while compiling as strict C11. */
#define _POSIX_C_SOURCE 200809L

#include "server.h"
#include "network.h"
#include "options.h"
#include "protocol.h"

#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define SERVER_READ_BUFFER_SIZE_BYTES 4096

/* Binds the socket to all IPv4 interfaces at the configured port; returns 0 or -1; allocates nothing. */
static int serverSocketBind(int socketDescriptor, const serverConfig *config)
{
    struct sockaddr_in address;

    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(config->portNumber);
    return bind(socketDescriptor, (struct sockaddr *)&address, sizeof(address));
}

/* Opens a TCP listener and reports failures; returns its descriptor (caller closes), or -1. */
static int serverListenOpen(const serverConfig *config)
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
    if (serverSocketBind(listenDescriptor, config) != 0) {
        return networkSocketFail(listenDescriptor, "bind");
    }
    if (listen(listenDescriptor, SOMAXCONN) != 0) {
        return networkSocketFail(listenDescriptor, "listen");
    }
    return listenDescriptor;
}

/* Decodes, optionally logs, and echoes one string; returns 0 or -1; frees decoded and encoded text. */
static int serverFrameProcess(int clientDescriptor, const char *frame, const serverConfig *config)
{
    // decode
    char *decodedString = protocolDecodeString(frame);

    if (decodedString == NULL) {
        return 0;
    }
    // print if verbose
    if (config->verboseEnabled) {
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
static void serverClientServe(int clientDescriptor, const serverConfig *config)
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
        if (serverFrameProcess(clientDescriptor, receivedBytes, config) != 0) {
            break;
        }
    }
    close(clientDescriptor);
}

/* Accepts and serves clients one at a time, forever; returns nothing. */
static void serverClientsAccept(int listenDescriptor, const serverConfig *config)
{
    for (;;) {
        int clientDescriptor = accept(listenDescriptor, NULL, NULL);

        if (clientDescriptor >= 0) {
            serverClientServe(clientDescriptor, config);
        }
    }
}

/* Starts the server; returns EXIT_FAILURE if the port cannot be opened, never returns otherwise. */
int main(int argc, char **argv)
{
    serverConfig config = {
        .portNumber = NETWORK_DEFAULT_PORT,
        .verboseEnabled = 0
    };

    if (optionsServerParse(argc, argv, &config) != 0) {
        return EXIT_FAILURE;
    }
    int listenDescriptor = serverListenOpen(&config);

    if (listenDescriptor < 0) {
        return EXIT_FAILURE;
    }
    printf("DSP server listening on port %d\n", config.portNumber);
    fflush(stdout);
    serverClientsAccept(listenDescriptor, &config);
    return EXIT_SUCCESS;
}
