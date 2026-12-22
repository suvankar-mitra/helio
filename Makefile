CC ?= cc
CFLAGS ?= -O2
SEED := stage0/common.c stage0/seed_parser.c stage0/checker.c stage0/codegen.c stage0/driver.c
HEADERS := stage0/helio.h stage0/helio_host.h stage0/version.h runtime/helio_rt.h
ROOT_DEFINE = '-DHELIO_ROOT="$(CURDIR)"'

.PHONY: all test bootstrap-check clean
all: helio

helio: $(SEED) $(HEADERS)
	$(CC) $(CFLAGS) -std=c99 -Wall -Wextra -Werror -pedantic $(ROOT_DEFINE) -DHELIO_RUNTIME_SHARED -Iruntime $(SEED) -o $@

test: helio
	sh tests/suite.sh ./helio

bootstrap-check: helio
	./helio bootstrap-check

clean:
	rm -f helio
