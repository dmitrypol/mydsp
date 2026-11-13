/* Encodes DSP strings and integers and decodes string frames using RESP-style framing. */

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

#define PROTOCOL_CRLF_SIZE_BYTES 2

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

/* Decodes one complete NUL-terminated string frame; returns a string (caller frees), or NULL on invalid/incomplete input or allocation failure. */
char *protocolDecodeString(const char *encodedFrame)
{
    // pointer that moves through frame: "$5\r\nhello\r\n" -> "\r\nhello\r\n" -> "hello\r\n".
    char *cursor;
    char *decodedString;        // "hello" followed by a C NUL terminator.
    uintmax_t stringSizeBytes;  // 5 payload bytes after parsing
    size_t remainingSizeBytes;  // 7 bytes ("hello" plus trailing CRLF).
    // Reject if the first character is not $ or the next character is not a digit.
    if (encodedFrame == NULL
        || encodedFrame[0] != '$'
        || encodedFrame[1] < '0'
        || encodedFrame[1] > '9') {
        return NULL;
    }
    stringSizeBytes = strtoumax(encodedFrame + 1, &cursor, 10);
    // check that next is CRLF
    if (strncmp(cursor, "\r\n", PROTOCOL_CRLF_SIZE_BYTES) != 0) {
        return NULL;
    }
    // move cursor forward
    cursor += PROTOCOL_CRLF_SIZE_BYTES;
    remainingSizeBytes = strlen(cursor);
    // check that length in header matches bytes left and remainder is CRLF
    if (remainingSizeBytes < PROTOCOL_CRLF_SIZE_BYTES
        || stringSizeBytes != remainingSizeBytes - PROTOCOL_CRLF_SIZE_BYTES
        || strcmp(cursor + stringSizeBytes, "\r\n") != 0) {
        return NULL;
    }
    // allocate zeroed-out buffer, for "hello" it's 6 bytes - 5 letters and 1 terminator
    decodedString = calloc((size_t)stringSizeBytes + 1, sizeof(char));
    if (decodedString == NULL) {
        return NULL;
    }
    // copy declared bytes from cursor for output
    memcpy(decodedString, cursor, (size_t)stringSizeBytes);
    return decodedString;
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
