/* Parses command-line options for the DSP server and client. */

#include "options.h"
#include "network.h"

#include <stdio.h>
#include <string.h>

#define OPTIONS_PORT_FLAG "--port"
#define OPTIONS_VERBOSE_FLAG "--verbose"
#define OPTIONS_MAX_PORT_NUMBER 65535
#define OPTIONS_DECIMAL_BASE 10

/* Parses a decimal port; returns 0 or -1 and writes the port on success; allocates nothing. */
static int optionsPortValueParse(const char *portText, int *portNumber)
{
    int parsedPortNumber = 0;

    if (portText[0] == '\0') {
        return -1;
    }
    for (size_t characterIndex = 0; portText[characterIndex] != '\0'; characterIndex++) {
        char character = portText[characterIndex];

        if (character < '0' || character > '9') {
            return -1;
        }
        parsedPortNumber = parsedPortNumber * OPTIONS_DECIMAL_BASE + character - '0';
        if (parsedPortNumber > OPTIONS_MAX_PORT_NUMBER) {
            return -1;
        }
    }
    if (parsedPortNumber == 0) {
        return -1;
    }
    *portNumber = parsedPortNumber;
    return 0;
}

/* Reports invalid port arguments; returns -1 and allocates nothing. */
static int optionsPortFail(void)
{
    fprintf(stderr, "Invalid port: expected %s followed by a number from 1 to %d\n",
            OPTIONS_PORT_FLAG, OPTIONS_MAX_PORT_NUMBER);
    return -1;
}

/* Parses shared port arguments; returns 0 or -1 and sets the caller's port; allocates nothing. */
static int optionsPortParse(int argc, char **argv, int *portNumber)
{
    *portNumber = NETWORK_DEFAULT_PORT;
    for (int argIndex = 1; argIndex < argc; argIndex++) {
        if (strcmp(argv[argIndex], OPTIONS_PORT_FLAG) != 0) {
            continue;
        }
        argIndex++;
        if (argIndex >= argc) {
            return optionsPortFail();
        }
        if (optionsPortValueParse(argv[argIndex], portNumber) != 0) {
            return optionsPortFail();
        }
    }
    return 0;
}

/* Parses server port and verbose options into caller-owned config; returns 0 or -1; allocates nothing. */
int optionsServerParse(int argc, char **argv, serverConfig *config)
{
    if (optionsPortParse(argc, argv, &config->portNumber) != 0) {
        return -1;
    }
    config->verboseEnabled = 0;
    for (int argIndex = 1; argIndex < argc; argIndex++) {
        if (strcmp(argv[argIndex], OPTIONS_VERBOSE_FLAG) == 0) {
            config->verboseEnabled = 1;
        }
    }
    return 0;
}

/* Parses the client port option; returns 0 or -1 and sets the caller's port; allocates nothing. */
int optionsCliParse(int argc, char **argv, int *portNumber)
{
    return optionsPortParse(argc, argv, portNumber);
}
