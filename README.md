# mydsp

A minimal C11 starting point for a custom RESP-style protocol called DSP.
The server and command-line client currently exit successfully without output.

Build and run the Tcl integration checks:

```sh
make
make test
./dsp-server
./dsp-cli
```

Build either executable individually with `make dsp-server` or `make dsp-cli`.
Both executables are copied to the repository root after compilation.

Or use CMake:

```sh
cmake -S . -B build/cmake
cmake --build build/cmake
ctest --test-dir build/cmake --output-on-failure
```

Requires a C compiler, Make or CMake 3.16+, and Tcl 8.6+ for tests.
Use `-DBUILD_TESTING=OFF` to configure CMake without Tcl.
