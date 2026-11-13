/* Test-only bridge from a type selector and value to the protocol encoder. */

#include "protocol.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DRIVER_ARGUMENT_COUNT 3
#define DRIVER_TYPE_ARGUMENT_INDEX 1
#define DRIVER_VALUE_ARGUMENT_INDEX 2

/* Encodes the selected value to stdout; returns an exit status and frees the encoded buffer. */
int main(int argc, char **argv)
{
    char *encodedString;
    int writeStatus;

    if (argc != DRIVER_ARGUMENT_COUNT) {
        return EXIT_FAILURE;
    }
    if (strcmp(argv[DRIVER_TYPE_ARGUMENT_INDEX], "string") != 0) {
        return EXIT_FAILURE;
    }
    encodedString = protocolEncodeString(argv[DRIVER_VALUE_ARGUMENT_INDEX]);
    if (encodedString == NULL) {
        return EXIT_FAILURE;
    }
    writeStatus = fputs(encodedString, stdout);
    free(encodedString);
    if (writeStatus == EOF || fflush(stdout) != 0) {
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
