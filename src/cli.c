/* Entry point for the DSP command-line client: connects to the server and forwards stdin to it. */

/* Expose POSIX socket APIs while compiling as strict C11. */
#define _POSIX_C_SOURCE 200809L

#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <unistd.h>

#define CLI_SERVER_HOST "127.0.0.1"
#define CLI_SERVER_PORT 6379
#define CLI_LINE_BUFFER_SIZE_BYTES 4096

/* Reports a failed socket call named by operation and closes the socket; returns -1. */
static int cliSocketFail(int socketDescriptor, const char *operation)
{
    perror(operation);
    close(socketDescriptor);
    return -1;
}

/* Opens a TCP connection to CLI_SERVER_HOST:CLI_SERVER_PORT; returns its descriptor (caller closes), or -1. */
static int cliConnectOpen(void)
{
    struct sockaddr_in address;
    int socketDescriptor = socket(AF_INET, SOCK_STREAM, 0);

    if (socketDescriptor < 0) {
        perror("socket");
        return -1;
    }
    memset(&address, 0, sizeof(address));
    address.sin_family = AF_INET;
    address.sin_port = htons(CLI_SERVER_PORT);
    if (inet_pton(AF_INET, CLI_SERVER_HOST, &address.sin_addr) != 1) {
        return cliSocketFail(socketDescriptor, "inet_pton");
    }
    if (connect(socketDescriptor, (struct sockaddr *)&address, sizeof(address)) != 0) {
        return cliSocketFail(socketDescriptor, "connect");
    }
    return socketDescriptor;
}

/* Sends each line of stdin to the server until stdin ends; returns nothing. */
static void cliInputForward(int socketDescriptor)
{
    char lineBuffer[CLI_LINE_BUFFER_SIZE_BYTES];

    while (fgets(lineBuffer, sizeof(lineBuffer), stdin) != NULL) {
        write(socketDescriptor, lineBuffer, strlen(lineBuffer));
    }
}

/* Connects to the server and forwards stdin; returns EXIT_FAILURE if the connection cannot be opened. */
int main(void)
{
    int socketDescriptor = cliConnectOpen();

    if (socketDescriptor < 0) {
        return EXIT_FAILURE;
    }
    printf("Connected to %s:%d\n", CLI_SERVER_HOST, CLI_SERVER_PORT);
    fflush(stdout);
    cliInputForward(socketDescriptor);
    close(socketDescriptor);
    return EXIT_SUCCESS;
}
