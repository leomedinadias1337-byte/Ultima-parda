# Build do PC. Para o Xbox 360 ver README (não incluído nesta entrega).
CC ?= gcc
CFLAGS ?= -std=gnu99 -O2 -Wall -Wextra -Wno-unused-parameter -Isrc
LDLIBS = -lm

CORE = src/route.c src/cabin.c src/game.c src/audio.c src/audio_out.c src/input.c \
       src/app.c src/data_gen.c

all: sinal_pc

sinal_pc: $(CORE) src/platform_pc.c
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

test_logic: $(CORE) tests/test_logic.c
	$(CC) $(CFLAGS) -o $@ $^ $(LDLIBS)

test: test_logic
	./test_logic

data:
	python3 tools/gen_data.py

run: sinal_pc
	./sinal_pc

clean:
	rm -f sinal_pc test_logic benchmark out/*.ppm out/*.wav out/save.bin

.PHONY: all test data run clean benchmark

benchmark: $(CORE) tools/benchmark.c
	$(CC) $(CFLAGS) -o benchmark $^ $(LDLIBS)
	./benchmark
