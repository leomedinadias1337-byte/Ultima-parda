# Posto Corvo - build desktop (C99). Requer gcc/clang e libX11 (apenas para a janela).
APP := posto_corvo
CC ?= cc
BUILD := build
CFLAGS ?= -O2 -std=c99 -Wall -Wextra -Wpedantic -Wshadow
CFLAGS += -Isrc -D_POSIX_C_SOURCE=200809L
LDLIBS := -lm

CORE := src/render.c src/font.c src/world.c src/audio.c src/game.c
OBJ := $(patsubst src/%.c,$(BUILD)/%.o,$(CORE)) $(BUILD)/main.o $(BUILD)/platform_x11.o

.PHONY: all clean test sanitize help
all: $(BUILD)/$(APP)

$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/$(APP): $(OBJ) | $(BUILD)
	$(CC) $(CFLAGS) -o $@ $(OBJ) $(LDLIBS) -lX11

$(BUILD)/test_core: tests/test_core.c $(CORE) | $(BUILD)
	$(CC) $(CFLAGS) -o $@ tests/test_core.c $(CORE) $(LDLIBS)

test: $(BUILD)/test_core $(BUILD)/$(APP)
	./$(BUILD)/test_core
	./$(BUILD)/$(APP) --run 3000
	./$(BUILD)/$(APP) --snapshot $(BUILD)/menu.ppm menu
	./$(BUILD)/$(APP) --snapshot $(BUILD)/outside.ppm outside
	./$(BUILD)/$(APP) --snapshot $(BUILD)/cabin.ppm cabin
	./$(BUILD)/$(APP) --snapshot $(BUILD)/tower.ppm tower
	./$(BUILD)/$(APP) --snapshot $(BUILD)/map.ppm map

sanitize: | $(BUILD)
	$(CC) -O1 -g -std=c99 -Wall -Wextra -Wpedantic -fsanitize=address,undefined -fno-omit-frame-pointer \
	  -Isrc -D_POSIX_C_SOURCE=200809L -o $(BUILD)/test_core_asan tests/test_core.c $(CORE) $(LDLIBS)
	ASAN_OPTIONS=detect_leaks=1 ./$(BUILD)/test_core_asan
	$(CC) -O1 -g -std=c99 -Wall -Wextra -Wpedantic -fsanitize=address,undefined -fno-omit-frame-pointer \
	  -Isrc -D_POSIX_C_SOURCE=200809L -o $(BUILD)/$(APP)_asan $(CORE) src/main.c src/platform_x11.c $(LDLIBS) -lX11
	ASAN_OPTIONS=detect_leaks=1 ./$(BUILD)/$(APP)_asan --run 4000

help:
	@echo "make            - compila o jogo (X11)"
	@echo "make test       - testes unitarios, estabilidade e capturas de cena"
	@echo "make sanitize   - repete os testes com ASan e UBSan"
	@echo "make clean      - remove build/"

clean:
	rm -rf $(BUILD)
