# Sinal Perdido: build desktop (X11), testes e capturas.
APP := sinal_perdido
CC ?= cc
BUILD_DIR := build
SRC := src/main.c src/engine/game.c src/engine/renderer.c src/engine/font.c src/engine/assets.c src/engine/anim.c \
       src/engine/font_data.c src/engine/scale.c src/engine/audio.c src/platform/platform_x11.c
OBJ := $(patsubst src/%.c,$(BUILD_DIR)/%.o,$(SRC))
CFLAGS ?= -O2 -std=c99 -Wall -Wextra -Wpedantic
CFLAGS += -Isrc -D_POSIX_C_SOURCE=199309L
DEPFLAGS := -MMD -MP
LDLIBS += -lX11 -lm

.PHONY: all clean test snapshot help

all: $(BUILD_DIR)/$(APP)

$(BUILD_DIR)/$(APP): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ) $(LDLIBS)

$(BUILD_DIR)/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(DEPFLAGS) -c $< -o $@

-include $(OBJ:.o=.d)


$(BUILD_DIR)/test_game: tests/test_game.c src/engine/game.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ tests/test_game.c src/engine/game.c -lm

$(BUILD_DIR)/test_audio: tests/test_audio.c src/engine/audio.c
	@mkdir -p $(BUILD_DIR)
	$(CC) $(CFLAGS) -o $@ tests/test_audio.c src/engine/audio.c -lm

test: $(BUILD_DIR)/test_game $(BUILD_DIR)/$(APP) $(BUILD_DIR)/test_audio
	./$(BUILD_DIR)/test_game
	./$(BUILD_DIR)/test_audio
	./$(BUILD_DIR)/$(APP) --self-test
	./$(BUILD_DIR)/$(APP) --snapshot $(BUILD_DIR)/cabine.ppm cabin
	./$(BUILD_DIR)/$(APP) --snapshot $(BUILD_DIR)/radio.ppm radio
	./$(BUILD_DIR)/$(APP) --snapshot $(BUILD_DIR)/interludio.ppm interlude
	./$(BUILD_DIR)/$(APP) --snapshot $(BUILD_DIR)/mapa.ppm map
	./$(BUILD_DIR)/$(APP) --snapshot $(BUILD_DIR)/selecao_mapa.ppm select_map
	./$(BUILD_DIR)/$(APP) --snapshot $(BUILD_DIR)/selecao_radio.ppm select_radio
	./$(BUILD_DIR)/$(APP) --snapshot $(BUILD_DIR)/selecao_caderno.ppm select_notebook
	./$(BUILD_DIR)/$(APP) --snapshot $(BUILD_DIR)/selecao_mapa_obj.ppm select_map
	./$(BUILD_DIR)/$(APP) --snapshot $(BUILD_DIR)/vista_tras_sel_quadro.ppm vista_tras_sel
	./$(BUILD_DIR)/$(APP) --snapshot $(BUILD_DIR)/vista_tras_sel_extintor.ppm vista_tras_sel_extintor
	./$(BUILD_DIR)/$(APP) --snapshot $(BUILD_DIR)/vista_tras_sel_cadeira.ppm vista_tras_sel_cadeira
	./$(BUILD_DIR)/$(APP) --snapshot $(BUILD_DIR)/vista_tras_sel_eletrico.ppm vista_tras_sel_eletrico

snapshot: $(BUILD_DIR)/$(APP)
	./$(BUILD_DIR)/$(APP) --snapshot $(BUILD_DIR)/cabine.ppm cabin

clean:
	rm -rf $(BUILD_DIR)

help:
	@echo "make          compila a versao X11 (PC)"
	@echo "make test     testes de logica + capturas em build/*.ppm"
	@echo "make snapshot gera build/cabine.ppm"
	@echo "make clean    remove build/"
