CC ?= cc
CFLAGS ?= -O2
SUPPORT := stage0/common.c stage0/checker.c stage0/codegen.c stage0/driver.c
SEED := $(SUPPORT) stage0/seed_parser.c
MODULES := $(wildcard compiler/*.hlo)
BUNDLE := build/compiler.hlo
HEADERS := stage0/helio.h stage0/helio_host.h stage0/version.h runtime/helio_rt.h runtime/helio_math.h
ROOT_DEFINE = '-DHELIO_ROOT="$(CURDIR)"'

.PHONY: all test docs-check bootstrap-check clean
.DELETE_ON_ERROR:
all: helio

helio: helio_stage0 $(BUNDLE) stage0/parser.c
	CC="$(CC)" ./helio_stage0 build $(BUNDLE) -o $@ --bootstrap-compiler

helio_stage0: $(SEED) $(HEADERS) Makefile
	$(CC) $(CFLAGS) -std=c99 -Wall -Wextra -Werror -pedantic $(ROOT_DEFINE) -DHELIO_RUNTIME_SHARED -Iruntime $(SEED) -o $@ -lm

$(BUNDLE): $(MODULES) compiler Makefile | build
	cat $(MODULES) > $@

build:
	mkdir -p $@

test: helio docs-check
	CC="$(CC)" sh tests/placement.sh
	CC="$(CC)" sh tests/suite.sh ./helio

docs-check:
	sh tests/docs.sh

bootstrap-check: helio
	CC="$(CC)" ./helio bootstrap-check

clean:
	rm -f helio helio_stage0 $(BUNDLE)
