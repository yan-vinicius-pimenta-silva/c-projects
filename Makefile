CC ?= cc
CFLAGS ?= -std=c17 -O2 -Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion
CPPFLAGS ?= -Iinclude

.PHONY: all test check sanitize clean

all: build/bininspect

build/bininspect: src/main.c src/bininspect.c include/bininspect.h
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o "$@" src/main.c src/bininspect.c -lm

build/test_bininspect: tests/test_bininspect.c src/bininspect.c include/bininspect.h
	mkdir -p build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(LDFLAGS) -o "$@" tests/test_bininspect.c src/bininspect.c -lm

test: build/test_bininspect
	./build/test_bininspect

check: all test
	sh tests/test_cli.sh

sanitize:
	mkdir -p build
	$(CC) $(CPPFLAGS) -std=c17 -g -O1 -Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion \
		-fsanitize=address,undefined -fno-omit-frame-pointer \
		-o build/test_bininspect_san tests/test_bininspect.c src/bininspect.c -lm
	./build/test_bininspect_san
	$(CC) $(CPPFLAGS) -std=c17 -g -O1 -Wall -Wextra -Wpedantic -Werror -Wshadow -Wconversion \
		-fsanitize=address,undefined -fno-omit-frame-pointer \
		-o build/bininspect_san src/main.c src/bininspect.c -lm
	printf 'ABAB' | ./build/bininspect_san --json - > /dev/null

clean:
	rm -rf build
