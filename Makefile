.PHONY: all dsp-server dsp-cli test clean
all:
	cmake -S . -B build
	cmake --build build

dsp-server dsp-cli:
	cmake -S . -B build
	cmake --build build --target $@

test: all
	ctest --test-dir build --output-on-failure

clean:
	@if [ -f build/CMakeCache.txt ]; then cmake --build build --target clean; fi
