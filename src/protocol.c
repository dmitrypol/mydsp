/* Encodes DSP strings and integers using RESP-style framing. */

#include "protocol.h"

#include <inttypes.h>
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

/*
 * 42 becomes ":42\r\n"; -7 becomes ":-7\r\n".
 *
 * : - identifies an integer.
 * % followed by PRId64 - inserts the signed 64-bit value in decimal.
 * \r\n - ends the frame (\r = carriage return, \n = line feed).
 * snprintf adds the C terminating NUL separately; it is not sent.
 */
#define PROTOCOL_INTEGER_FORMAT ":%" PRId64 "\r\n"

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
    char *encodedFrame = malloc(bufferSizeBytes);

    // Return NULL if allocation fails.
    if (encodedFrame == NULL) {
        return NULL;
    }
    // Fill the buffer with the header, payload, final CRLF, and terminating NUL.
    snprintf(encodedFrame, bufferSizeBytes, PROTOCOL_STRING_FORMAT, stringSizeBytes, string);
    return encodedFrame;
}

/* Encodes an integer; returns a NUL-terminated buffer (caller frees), or NULL if allocation fails. */
char *protocolEncodeInteger(int64_t value)
{
    // Measure the complete integer frame, excluding the terminating NUL.
    size_t encodedSizeBytes = (size_t)snprintf(NULL, 0, PROTOCOL_INTEGER_FORMAT, value);
    // Reserve one extra byte for the C terminating NUL, which is not sent.
    size_t bufferSizeBytes = encodedSizeBytes + 1;
    char *encodedFrame = malloc(bufferSizeBytes);

    if (encodedFrame == NULL) {
        return NULL;
    }
    snprintf(encodedFrame, bufferSizeBytes, PROTOCOL_INTEGER_FORMAT, value);
    return encodedFrame;
}
