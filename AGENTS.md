Use https://valkey.io/topics/protocol/ RESP3 as guidance to build simple custom protocol called DSP.  
Focus on code readability
Keep each function up to 25 lines, each file no more than 500 lines
Each function does one thing, and its name says what
Put a short comment above every function saying what it does, what it returns, and who frees anything it allocates
One if statement per line. No chained assignments or clever pointer tricks.
Look for opportunities to DRY up code and extract repeated logic into helper functions.
Keep application source code and headers in src/, with a handful of small, focused modules.

Inside every .c file, in this order
1. File comment
2. Includes: the file's own header first, then other project headers, then system headers
3. Constants and macros: named values instead of magic numbers
4. Structs: types used only inside this file.
5. Static helpers: small private functions, each doing one thing
6. Public functions: in the same order as the header lists them

Inside every .h file, in this order
1. An include guard, for example VALKEY_CLI_RESP_H.
2. Only the includes the header needs.
3. Public constants.
4. Public types.
5. Public function prototypes, each with a one-line comment.
6. #endif.

Naming
Functions are lowerCamelCase with a module prefix
Types are lowerCamelCase typedefs
Constants are UPPER_SNAKE_CASE
File names are lower_snake_case
Use the lifecycle verbs consistently: Create/Destroy for heap objects, Init/Deinit for structs the caller owns, Open/Close for sockets, Get/Set for fields.
No single-letter or very short variable names
Use argc and argv
Say whether a number is a count, an index or a size, and give units: bufferSizeBytes, timeoutMilliseconds.

Agent workflow: build and smoke tests
Do not create Git branches or Git commits.
Keep changes small.
After every change, no matter how small run tests
Integration tests only using TCL; no unit tests. Add a test for each new reply type or feature.
If the build or any test fails, fix it before doing anything else. Never call a task done while tests are failing.
In your summary, show the test result, say what changed