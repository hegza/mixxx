# Reproducible build for the loop-control feature branch.
#
# Dependencies: cmake, gcc (or clang), Qt6 dev packages, git, just.
#
# Notes:
# - `mold` is disabled because it cannot parse GCC 16's `libatomic_asneeded.so`
#   linker script (`INPUT ( AS_NEEDED ( -latomic ) )`). The system default
#   (`alts` -> `ld.bfd`) is used instead.
# - `BUILD_TESTING=ON` requires GoogleTest, which `just gtest` builds from
#   source into /tmp.

build_dir := "build"
install_prefix := "/usr/local"
jobs := `nproc`
gtest_src := "/tmp/opencode/googletest"
gtest_prefix := "/tmp/opencode/gtest-install"

# Build GoogleTest from source (required for `test`/`test-loop`). Skips the
# rebuild if it is already installed (e.g. so a reboot that clears /tmp does
# not break `just build`).
gtest:
	@if [ -f {{gtest_prefix}}/lib/cmake/GTest/GTestConfig.cmake ]; then \
		echo "GoogleTest already installed at {{gtest_prefix}}"; \
	else \
		echo "Building GoogleTest into {{gtest_prefix}} ..."; \
		rm -rf {{gtest_src}} {{gtest_prefix}}; \
		git clone --depth 1 https://github.com/google/googletest.git {{gtest_src}}; \
		cmake -S {{gtest_src}} -B {{gtest_src}}/build \
			-DCMAKE_BUILD_TYPE=Release \
			-DCMAKE_INSTALL_PREFIX={{gtest_prefix}} \
			-DCMAKE_INSTALL_LIBDIR=lib; \
		cmake --build {{gtest_src}}/build -j{{jobs}}; \
		cmake --install {{gtest_src}}/build; \
	fi

# Configure the build tree.
configure: gtest
	cmake -S . -B {{build_dir}} \
		-DCMAKE_BUILD_TYPE=Release \
		-DCMAKE_INSTALL_PREFIX={{install_prefix}} \
		-DMOLD_SUPPORT=OFF \
		-DBUILD_TESTING=ON \
		-DCMAKE_PREFIX_PATH={{gtest_prefix}}

# Build the mixxx and mixxx-test binaries.
build: configure
	cmake --build {{build_dir}} -j{{jobs}}

# Run the loop-control related test suites.
test: build
	{{build_dir}}/mixxx-test \
		--gtest_filter='LoopingControlTest.*:HotcueControlTest.*:CueControlTest.*:EngineBufferTest.*:WPushButtonTest.*'

# Run only the loop-control engine tests (faster).
test-loop: build
	{{build_dir}}/mixxx-test --gtest_filter='LoopingControlTest.*'

# Install to the configured prefix (requires sudo).
install: build
	sudo cmake --install {{build_dir}}

# Remove the build directory for a clean rebuild.
clean:
	rm -rf {{build_dir}}

# Full reproducible build from scratch: gtest + configure + build + test.
all: gtest build test
