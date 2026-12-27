# Builds every example. Cross build:  make CC=aarch64-linux-gnu-gcc BUILD=build-arm64
CC      ?= gcc
BUILD   ?= build
CFLAGS  ?= -std=gnu17 -Wall -Wextra -O2 -g
LDLIBS  ?= -pthread -lrt
SRC     := $(wildcard ch*/*.c gateway/*.c)
ifneq ($(findstring aarch64,$(CC)),)
SRC     := $(filter-out %_sdbus.c,$(SRC))
endif
BIN     := $(SRC:%.c=$(BUILD)/%)

all: $(BIN)

$(BUILD)/%: %.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS)

$(BUILD)/%_sdbus: %_sdbus.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -o $@ $< $(LDLIBS) -lsystemd

clean:
	rm -rf build build-arm64
.PHONY: all clean
