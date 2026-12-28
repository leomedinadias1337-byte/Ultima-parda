# Intervalo - build desktop (C99). Requer gcc/clang, make, e libX11 (so para a janela).
APP := intervalo
CC ?= cc
BUILD := build
CFLAGS ?= -O2 -std=c99 -Wall -Wextra -Wpedantic -Wshadow
CFLAGS += -Isrc -D_POSIX_C_SOURCE=200809L
LDLIBS := -lm

# Nucleo portavel: nada aqui usa X11, arquivos ou rede.
CORE := src/gfx.c src/text.c src/font_data.c src/chars.c src/scenes.c src/audio.c \
        src/script.c src/script_data.c src/game.c src/ui.c
OBJ := $(patsubst src/%.c,$(BUILD)/%.o,$(CORE)) $(BUILD)/main.o $(BUILD)/platform_x11.o

.PHONY: all clean test sanitize help
all: $(BUILD)/$(APP)

$(BUILD)/%.o: src/%.c | $(BUILD)
	$(CC) $(CFLAGS) -c $< -o $@

$(BUILD):
	mkdir -p $(BUILD)

src/font_data.c: tools/gen_font.py
	python3 tools/gen_font.py src/font_data.c

src/script_data.c: tools/gen_script.py $(wildcard script/*.vn)
	python3 tools/gen_script.py

$(BUILD)/$(APP): $(OBJ) | $(BUILD)
	$(CC) $(CFLAGS) -o $@ $(OBJ) $(LDLIBS) -lX11

$(BUILD)/test_core: tests/test_core.c $(CORE) | $(BUILD)
	$(CC) $(CFLAGS) -o $@ tests/test_core.c $(CORE) $(LDLIBS)

test: $(BUILD)/test_core $(BUILD)/$(APP)
	./$(BUILD)/test_core
	python3 tools/check_script.py
	@for s in 1 2 3 4 5 6 7 8; do ./$(BUILD)/$(APP) --autoplay $$s || exit 1; done
	./$(BUILD)/$(APP) --info
	@for t in titulo historia escolha visitas caderno log galeria; do \
	  ./$(BUILD)/$(APP) --snapshot $(BUILD)/$$t.ppm $$t || exit 1; done
	./$(BUILD)/$(APP) --export-audio $(BUILD)/audio.wav

sanitize: | $(BUILD)
	$(CC) -O1 -g -std=c99 -Wall -Wextra -Wpedantic -fsanitize=address,undefined -fno-omit-frame-pointer \
	  -Isrc -D_POSIX_C_SOURCE=200809L -o $(BUILD)/test_core_asan tests/test_core.c $(CORE) $(LDLIBS)
	ASAN_OPTIONS=detect_leaks=1 ./$(BUILD)/test_core_asan

help:
	@echo "make            - compila (X11)"
	@echo "make test       - testes, roteiro, autoplay, capturas e audio"
	@echo "make sanitize   - testes com ASan e UBSan"
	@echo "make clean      - remove build/"

clean:
	rm -rf $(BUILD)
