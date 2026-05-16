# SPDX-License-Identifier: BSD-3-Clause
# Copyright 2026 Vincent Jardin, Free Mobile <vjardin@free.fr>
#
# dpll-cli build. Links against the kernel's tools/net/ynl libynl
# (ynl.c) and the YAML-autogen dpll-user.{c,h}. Three files in total
# go into the link, no kernel patch involved.
#
# Usage:
#   make LINUX_DIR=/path/to/linux                       # host build
#   make LINUX_DIR=/path/to/linux STATIC=1              # host static
#   make CROSS_COMPILE=aarch64-linux-gnu- LINUX_DIR=... STATIC=1
#                                                       # aarch64 static
#
# LINUX_DIR must point at a kernel tree with
# tools/net/ynl/generated/dpll-user.{c,h} already produced (run
# `make -C tools/net/ynl` once)

LINUX_DIR ?= ../linux

YNL_DIR   := $(LINUX_DIR)/tools/net/ynl
YNL_LIB   := $(YNL_DIR)/lib
YNL_GEN   := $(YNL_DIR)/generated
UAPI_DPLL := $(LINUX_DIR)/include/uapi/linux/dpll.h

CROSS_COMPILE ?=
CC := $(CROSS_COMPILE)gcc

# Override the glibc shipped <linux/dpll.h> with the kernel tree's own
CFLAGS  ?= -O2 -Wall -Wextra -Wno-unused-parameter -std=gnu11
CPPFLAGS := -I$(YNL_LIB) -I$(YNL_GEN) \
            -D_LINUX_DPLL_H -include $(UAPI_DPLL)
LDFLAGS  ?=

ifeq ($(STATIC),1)
  LDFLAGS += -static -static-libgcc
endif

SRC := dpll-cli.c $(YNL_LIB)/ynl.c $(YNL_GEN)/dpll-user.c
BIN := dpll-cli

all: $(BIN)

$(BIN): $(SRC) $(YNL_GEN)/dpll-user.h $(YNL_LIB)/ynl.h
	@[ -f $(YNL_GEN)/dpll-user.c ] || { \
		echo "ERROR: $(YNL_GEN)/dpll-user.c missing -- run"; \
		echo "       make -C $(YNL_DIR) generated"; \
		echo "       (needs python3-jsonschema + python3-yaml on the host)"; \
		exit 1; }
	$(CC) $(CFLAGS) $(CPPFLAGS) $(SRC) $(LDFLAGS) -o $@

clean:
	rm -f $(BIN)

.PHONY: all clean
