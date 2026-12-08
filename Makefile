# Tensor Pets: build the pet tools and pet tests against the Bolt PCHIE harness.
#
# The harness comes from the git submodule external/bolt-pch-ie. Its library is built
# here without its own pet files (src/harness/pet_*.c), and the pet layer is compiled
# from this repository instead, so each pet symbol is defined exactly once.
#
#   make            # Linux or WSL: build/pchie_pet, build/pchie_playground, the pet tests
#   make test       # build, then run the three pet tests
#   make OPENMP=0   # without OpenMP (same output bit for bit, only slower)
#   make windows    # MSYS2 mingw-w64: build-win/*.exe (OpenMP off, static)
#   make clean

PCHIE ?= external/bolt-pch-ie
CC ?= gcc
AR ?= ar
BUILD ?= build
EXE ?=
OPENMP ?= 1

CFLAGS = -std=c11 -Wall -Wextra -Werror -O2 -ffp-contract=off -fno-fast-math -fno-builtin
ifneq (,$(findstring x86_64,$(shell $(CC) -dumpmachine)))
CFLAGS += -mfpmath=sse -msse2
endif
ifeq ($(OPENMP),1)
CFLAGS += -fopenmp
endif
# Linux glibc's fortified snprintf makes gcc warn that tools/pet_verify_cache.h may truncate a
# cached line (it does truncate, safely, by design). Keep that one warning a warning; the same
# files fail to build in Bolt PCHIE 5b6ca9a on Linux gcc 13 for the same reason.
CFLAGS += -Wno-error=format-truncation
# This repository's include/ comes first, so the pet headers are the ones here.
CPPFLAGS = -Iinclude -Itools -I$(PCHIE)/include -I$(PCHIE)/src/ternary $(EXTRA_CPPFLAGS)
LDLIBS = -lm -lpthread $(LDLIBS_EXTRA)

# The harness library: every harness source except its pet files and its CUDA backend.
HARNESS_DIRS = src src/ternary src/runtime src/ternary_core src/core src/harness src/research src/rl src/auth src/anchor src/neml src/maze src/trace src/vision
HARNESS_SRC = $(filter-out $(PCHIE)/src/harness/pet_%.c,$(foreach d,$(HARNESS_DIRS),$(wildcard $(PCHIE)/$(d)/*.c)))
HARNESS_OBJ = $(patsubst $(PCHIE)/%.c,$(BUILD)/pchie/%.o,$(HARNESS_SRC))

# The pet layer, from this repository.
PET_SRC = src/harness/pet_seat.c src/harness/pet_session.c src/harness/pet_engine_setup.c
PET_OBJ = $(patsubst %.c,$(BUILD)/pet/%.o,$(PET_SRC))

TOOLS = pchie_pet pchie_playground
PET_TESTS = test_pet_session test_pet_engine_setup test_pet_verify_cache
LIBS = $(BUILD)/libtensorpets.a $(BUILD)/libpchie_harness.a

.PHONY: all test clean windows
all: $(addprefix $(BUILD)/,$(addsuffix $(EXE),$(TOOLS)) $(PET_TESTS))

$(BUILD)/libpchie_harness.a: $(HARNESS_OBJ)
	$(AR) rcs $@ $^
$(BUILD)/libtensorpets.a: $(PET_OBJ)
	$(AR) rcs $@ $^

$(BUILD)/pchie/%.o: $(PCHIE)/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@
$(BUILD)/pet/%.o: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CPPFLAGS) $(CFLAGS) -MMD -MP -c $< -o $@
-include $(HARNESS_OBJ:.o=.d) $(PET_OBJ:.o=.d)

$(BUILD)/%$(EXE): tools/%.c $(LIBS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBS) $(EXTRA_LDFLAGS) $(LDLIBS) -o $@
$(addprefix $(BUILD)/,$(PET_TESTS)): $(BUILD)/%: tests/%.c $(LIBS)
	$(CC) $(CPPFLAGS) $(CFLAGS) $< $(LIBS) $(EXTRA_LDFLAGS) $(LDLIBS) -o $@

test: all
	@for t in $(PET_TESTS); do $(BUILD)/$$t > $(BUILD)/$$t.log 2>&1 || { cat $(BUILD)/$$t.log; echo "$$t FAILED"; exit 1; }; echo "$$t: $$(tail -n 1 $(BUILD)/$$t.log)"; done

windows:
	$(MAKE) CC=x86_64-w64-mingw32-gcc AR=ar BUILD=build-win EXE=.exe OPENMP=0 EXTRA_CPPFLAGS=-D__USE_MINGW_ANSI_STDIO=1 EXTRA_LDFLAGS=-static LDLIBS_EXTRA="-lshell32 -lbcrypt" all

clean:
	rm -rf build build-win
