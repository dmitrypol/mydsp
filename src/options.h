#ifndef DSP_OPTIONS_H
#define DSP_OPTIONS_H

/* Parses --port and --verbose; returns 0 or -1 and sets caller-owned values; allocates nothing. */
int optionsServerParse(int argc, char **argv, int *portNumber, int *verboseEnabled);

/* Parses --port or uses the default; returns 0 or -1 and sets the caller's port; allocates nothing. */
int optionsCliParse(int argc, char **argv, int *portNumber);

#endif
