/* Entry point for the DSP server: listens on TCP port 6379 and accepts clients. */

/* Expose POSIX socket APIs while compiling as strict C11. */
#define _POSIX_C_SOURCE 200809L

#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define SERVER_PORT 6379
#define SERVER_READ_BUFFER_SIZE_BYTES 4096
#define SERVER_VERBOSE_FLAG "--verbose"

/* Reports a failed socket call named by operation and closes the socket; returns -1. */
static int serverSocketFail(int socketDescriptor, const char *operation)
{
    perror(operation);
    close(socketDescriptor);
    return -1;
}

/* Binds the socket to all IPv4 interfaces at SERVER_PORT; returns 0 on success, -1 on error. */
static int serverSocketBind(int socketDescriptor)
{
    struct sockaddr_in address;

    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = htonl(INADDR_ANY);
    address.sin_port = htons(SERVER_PORT);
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
        return serverSocketFail(listenDescriptor, "setsockopt (SO_REUSEADDR)");
    }
    if (serverSocketBind(listenDescriptor) != 0) {
        return serverSocketFail(listenDescriptor, "bind");
    }
    if (listen(listenDescriptor, SOMAXCONN) != 0) {
        return serverSocketFail(listenDescriptor, "listen");
    }
    return listenDescriptor;
}

/* Checks whether SERVER_VERBOSE_FLAG was passed on the command line; returns 1 if so, else 0. */
static int serverArgsVerbose(int argc, char **argv)
{
    for (int argIndex = 1; argIndex < argc; argIndex++) {
        if (strcmp(argv[argIndex], SERVER_VERBOSE_FLAG) == 0) {
            return 1;
        }
    }
    return 0;
}

/* Reads from a client until it disconnects, printing each chunk to stdout when verboseEnabled; returns nothing. */
static void serverClientServe(int clientDescriptor, int verboseEnabled)
{
    char readBuffer[SERVER_READ_BUFFER_SIZE_BYTES];
    ssize_t readSizeBytes = read(clientDescriptor, readBuffer, sizeof(readBuffer));

    while (readSizeBytes > 0) {
        if (verboseEnabled) {
            fwrite(readBuffer, 1, (size_t)readSizeBytes, stdout);
            fflush(stdout);
        }
        readSizeBytes = read(clientDescriptor, readBuffer, sizeof(readBuffer));
    }
    close(clientDescriptor);
}

/* Accepts and serves clients one at a time, forever; returns nothing. */
static void serverClientsAccept(int listenDescriptor, int verboseEnabled)
{
    for (;;) {
        int clientDescriptor = accept(listenDescriptor, NULL, NULL);

        if (clientDescriptor >= 0) {
            serverClientServe(clientDescriptor, verboseEnabled);
        }
    }
}

/* Starts the server; returns EXIT_FAILURE if the port cannot be opened, never returns otherwise. */
int main(int argc, char **argv)
{
    int verboseEnabled = serverArgsVerbose(argc, argv);
    int listenDescriptor = serverListenOpen();

    if (listenDescriptor < 0) {
        return EXIT_FAILURE;
    }
    printf("DSP server listening on port %d\n", SERVER_PORT);
    fflush(stdout);
    serverClientsAccept(listenDescriptor, verboseEnabled);
    return EXIT_SUCCESS;
}
