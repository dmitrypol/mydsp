/* Entry point for the DSP client: sends stdin lines and displays decoded server replies. */

/* Expose POSIX socket APIs while compiling as strict C11. */
#define _POSIX_C_SOURCE 200809L

#include "options.h"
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
#define CLI_REPLY_BUFFER_SIZE_BYTES 4096

static int cliServerPortNumber = NETWORK_DEFAULT_PORT;

/* Opens a connection to CLI_SERVER_HOST at cliServerPortNumber; returns its descriptor (caller closes), or -1. */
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
    address.sin_port = htons(cliServerPortNumber);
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
        printf("%s:%d> ", CLI_SERVER_HOST, cliServerPortNumber);
        fflush(stdout);
    }
    return fgets(lineBuffer, (int)bufferSizeBytes, stdin) != NULL;
}

/* Reads one reply and prints its text; returns 0 or -1 and frees decoded text; assumes one complete frame per read. */
static int cliReplyPrint(int socketDescriptor)
{
    char replyBuffer[CLI_REPLY_BUFFER_SIZE_BYTES];
    // copy the bytes that arrived into the buffer
    ssize_t receivedSizeBytes = read(socketDescriptor, replyBuffer, sizeof(replyBuffer) - 1);

    if (receivedSizeBytes <= 0) {
        fputs("Failed to receive server reply\n", stderr);
        return -1;
    }
    // C string needs null terminator to mark end
    replyBuffer[receivedSizeBytes] = '\0';
    char *decodedString = protocolDecodeString(replyBuffer);
    if (decodedString == NULL) {
        fputs("Invalid server reply\n", stderr);
        return -1;
    }
    // output in the cli
    fputs(decodedString, stdout);
    fflush(stdout);
    free(decodedString);
    return 0;
}

/* Sends stdin lines and prints replies; returns an exit status and frees each encoded buffer. */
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
        if (cliReplyPrint(socketDescriptor) != 0) {
            return EXIT_FAILURE;
        }
    }
    // return success on normal EOF, failure on encoding/send failure
    return EXIT_SUCCESS;
}

/* Connects and forwards stdin; returns an exit status and closes its socket; allocates nothing. */
int main(int argc, char **argv)
{
    if (optionsCliParse(argc, argv, &cliServerPortNumber) != 0) {
        return EXIT_FAILURE;
    }
    int socketDescriptor = cliConnectOpen();

    if (socketDescriptor < 0) {
        return EXIT_FAILURE;
    }
    printf("Connected to %s:%d\n", CLI_SERVER_HOST, cliServerPortNumber);
    fflush(stdout);
    int exitStatus = cliInputForward(socketDescriptor);
    close(socketDescriptor);
    return exitStatus;
}
