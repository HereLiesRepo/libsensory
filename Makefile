# libsensory: `make check` runs everything below.
CC ?= cc
CXX ?= c++
CFLAGS ?= -std=c99 -O2 -Wall -Wextra -Wpedantic -Wshadow -Werror

.PHONY: check test asan cxx demo control clean

check: test asan cxx demo control
	@echo "libsensory: all checks passed"

build:
	mkdir -p build

test: | build
	$(CC) $(CFLAGS) tests/test_libsensory.c -o build/test_libsensory -lm
	build/test_libsensory

# the same tests with address and undefined-behaviour checking
asan: | build
	$(CC) -std=c99 -g -O1 -Wall -Wextra -Werror -fsanitize=address,undefined \
	  -fno-sanitize-recover=all tests/test_libsensory.c -o build/test_asan -lm
	build/test_asan

# the header must build as C++ too, since most games are C++
cxx: | build
	printf '#define LIBSENSORY_IMPLEMENTATION\n#include "libsensory.h"\nint main(){ls_context*c=ls_create(0);ls_update(c,0.1f);ls_destroy(c);return 0;}\n' > build/cxx_check.cpp
	$(CXX) -std=c++11 -Wall -Wextra -Werror -I. build/cxx_check.cpp -o build/cxx_check
	build/cxx_check

# end to end: a scripted game scene, and a real WAV read as a game's mix
demo: | build
	$(CC) $(CFLAGS) examples/radar_demo.c -o build/radar_demo -lm
	$(CC) $(CFLAGS) examples/make_demo_wav.c -o build/make_demo_wav -lm
	$(CC) $(CFLAGS) examples/wav_cues.c -o build/wav_cues -lm
	build/radar_demo > build/radar_demo.txt
	grep -q 'Footsteps (2), behind you to the left' build/radar_demo.txt
	grep -q 'Radio: Contact behind you!' build/radar_demo.txt
	build/make_demo_wav build/demo.wav
	build/wav_cues build/demo.wav > build/wav_cues.txt
	cat build/wav_cues.txt
	test "$$(grep -c 'ahead to the left' build/wav_cues.txt)" = 3
	grep -q 'ahead to the right' build/wav_cues.txt
	grep -q 'Low rumble, ahead' build/wav_cues.txt

# the tests must catch a broken library: left and right swapped, and
# merging turned off. Each broken copy has to FAIL the tests.
control: | build
	mkdir -p build/control
	sed 's|"../libsensory.h"|"libsensory.h"|' tests/test_libsensory.c > build/control/test.c
	sed 's/cue->azimuth = atan2f(l.x, l.z);/cue->azimuth = atan2f(-l.x, l.z);/' libsensory.h > build/control/libsensory.h
	! cmp -s libsensory.h build/control/libsensory.h
	$(CC) $(CFLAGS) build/control/test.c -o build/control/t1 -lm
	if build/control/t1 > /dev/null 2>&1; then echo "control FAILED: swapped left/right passed"; exit 1; fi
	sed 's/o->count++;/(void)o; continue;/' libsensory.h > build/control/libsensory.h
	! cmp -s libsensory.h build/control/libsensory.h
	$(CC) $(CFLAGS) build/control/test.c -o build/control/t2 -lm
	if build/control/t2 > /dev/null 2>&1; then echo "control FAILED: broken merging passed"; exit 1; fi
	@echo "control: both broken builds were caught"

clean:
	rm -f build/control/* build/*.txt build/*.wav build/*.cpp
	rm -f build/test_libsensory build/test_asan build/cxx_check build/radar_demo build/make_demo_wav build/wav_cues
