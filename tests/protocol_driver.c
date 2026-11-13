/* Test-only bridge from an operation selector and value to the protocol module. */

#include "protocol.h"

#include <errno.h>
#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define DRIVER_ARGUMENT_COUNT 3
#define DRIVER_TYPE_ARGUMENT_INDEX 1
#define DRIVER_VALUE_ARGUMENT_INDEX 2
#define DRIVER_DECIMAL_BASE 10

/* Parses and encodes a signed 64-bit value; returns a buffer (caller frees), or NULL on invalid input/allocation failure. */
static char *driverIntegerEncode(const char *value)
{
    char *endPointer;
    intmax_t parsedValue;

    errno = 0;
    parsedValue = strtoimax(value, &endPointer, DRIVER_DECIMAL_BASE);
    if (errno != 0 || endPointer == value || *endPointer != '\0' || parsedValue < INT64_MIN || parsedValue > INT64_MAX) {
        return NULL;
    }
    return protocolEncodeInteger((int64_t)parsedValue);
}

/* Processes the requested operation; returns a buffer (caller frees), or NULL on unsupported operation or protocol failure. */
static char *driverValueEncode(const char *type, const char *value)
{
    if (strcmp(type, "string") == 0) {
        return protocolEncodeString(value);
    }
    if (strcmp(type, "integer") == 0) {
        return driverIntegerEncode(value);
    }
    if (strcmp(type, "decode-string") == 0) {
        return protocolDecodeString(value);
    }
    return NULL;
}

/* Writes the selected result to stdout; returns an exit status and frees the result buffer. */
int main(int argc, char **argv)
{
    char *encodedString;
    int writeStatus;

    if (argc != DRIVER_ARGUMENT_COUNT) {
        return EXIT_FAILURE;
    }
    encodedString = driverValueEncode(argv[DRIVER_TYPE_ARGUMENT_INDEX], argv[DRIVER_VALUE_ARGUMENT_INDEX]);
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
