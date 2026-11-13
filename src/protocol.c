/* Encodes C strings in DSP using RESP-style string framing. */

#include "protocol.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/*
 * "hello" becomes "$5\r\nhello\r\n"
 *
 * $ - specifies it as string
 * %zu - string byte length
 * first \r\n - ends the header (\r = carriage return, \n = line feed).
 * %s - inserts the string
 * final \r\n - ends the frame
 * snprintf adds the C terminating NUL separately; it is not part of the wire format
 */
#define PROTOCOL_STRING_FORMAT "$%zu\r\n%s\r\n"

/* Encodes a NUL-terminated string; returns a NUL-terminated buffer (caller frees), or NULL if allocation fails. */
char *protocolEncodeString(const char *string)
{
    // Count payload bytes, excluding the terminating NUL.
    size_t stringSizeBytes = strlen(string);
    // Measure the complete encoded message without writing it, excluding the terminating NUL.
    size_t encodedSizeBytes = (size_t)snprintf(NULL, 0, PROTOCOL_STRING_FORMAT, stringSizeBytes, string);
    // Reserve one extra byte for the terminating NUL.
    size_t bufferSizeBytes = encodedSizeBytes + 1;
    // Reserve memory for the encoded string.
    char *encodedString = malloc(bufferSizeBytes);

    // Return NULL if allocation fails.
    if (encodedString == NULL) {
        return NULL;
    }
    // Fill the buffer with the header, payload, final CRLF, and terminating NUL.
    snprintf(encodedString, bufferSizeBytes, PROTOCOL_STRING_FORMAT, stringSizeBytes, string);
    return encodedString;
}
