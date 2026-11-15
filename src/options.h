#ifndef DSP_OPTIONS_H
#define DSP_OPTIONS_H

#include "server.h"

/* Parses --port and --verbose into caller-owned config; returns 0 or -1 and allocates nothing. */
int optionsServerParse(int argc, char **argv, serverConfig *config);

/* Parses --port or uses the default; returns 0 or -1 and sets the caller's port; allocates nothing. */
int optionsCliParse(int argc, char **argv, int *portNumber);

#endif
