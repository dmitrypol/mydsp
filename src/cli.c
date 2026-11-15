/* Entry point for the DSP command-line client: connects to the server and forwards stdin to it. */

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

#define CLI_SERVER_HOST "127.0.0.1"
#define CLI_LINE_BUFFER_SIZE_BYTES 4096

/* Opens a TCP connection to CLI_SERVER_HOST:NETWORK_DEFAULT_PORT; returns its descriptor (caller closes), or -1. */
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
    address.sin_port = htons(NETWORK_DEFAULT_PORT);
    if (inet_pton(AF_INET, CLI_SERVER_HOST, &address.sin_addr) != 1) {
        return networkSocketFail(socketDescriptor, "inet_pton");
    }
    if (connect(socketDescriptor, (struct sockaddr *)&address, sizeof(address)) != 0) {
        return networkSocketFail(socketDescriptor, "connect");
    }
    return socketDescriptor;
}

/* Prompts for terminal input and reads a line; returns 1 on success, 0 on EOF/error; allocates nothing. */
static int cliInputRead(char *lineBuffer, size_t bufferSizeBytes)
{
    // check if input is coming from terminal
    if (isatty(STDIN_FILENO)) {
        printf("%s:%d> ", CLI_SERVER_HOST, NETWORK_DEFAULT_PORT);
        fflush(stdout);
    }
    return fgets(lineBuffer, (int)bufferSizeBytes, stdin) != NULL;
}

/* Encodes and sends stdin lines; returns an exit status and frees each encoded buffer. */
static int cliInputForward(int socketDescriptor)
{
    char lineBuffer[CLI_LINE_BUFFER_SIZE_BYTES];

    // pass pointer to the beginning of array plus the size
    while (cliInputRead(lineBuffer, sizeof(lineBuffer))) {
        char *encodedString = protocolEncodeString(lineBuffer);

        if (encodedString == NULL) {
            return EXIT_FAILURE;
        }
        int sendResult = networkSendAll(socketDescriptor, encodedString, strlen(encodedString));
        free(encodedString);
        if (sendResult != 0) {
            return EXIT_FAILURE;
        }
    }
    // return success on normal EOF, failure on encoding/send failure
    return EXIT_SUCCESS;
}

/* Connects and forwards stdin; returns an exit status and closes its socket; allocates nothing. */
int main(void)
{
    int socketDescriptor = cliConnectOpen();

    if (socketDescriptor < 0) {
        return EXIT_FAILURE;
    }
    printf("Connected to %s:%d\n", CLI_SERVER_HOST, NETWORK_DEFAULT_PORT);
    fflush(stdout);
    int exitStatus = cliInputForward(socketDescriptor);
    close(socketDescriptor);
    return exitStatus;
}
