CC := cc
TARGET := build/tank_battle
SRC := $(shell find src -name '*.c' | sort)
CFLAGS := -std=c11 -O2 -Wall -Wextra -pedantic $(shell pkg-config --cflags sdl2)
LDFLAGS := $(shell pkg-config --libs sdl2) -lm

.PHONY: all run clean smoke app package-mac dmg package-dmg

all: $(TARGET)

$(TARGET): $(SRC)
	mkdir -p build
	$(CC) $(CFLAGS) $(SRC) -o $(TARGET) $(LDFLAGS)

run: $(TARGET)
	./$(TARGET)

smoke: $(TARGET)
	SDL_VIDEODRIVER=dummy ./$(TARGET) --smoke-test

app: $(TARGET)
	sh ./scripts/package_macos_app.sh

package-mac: app

dmg: $(TARGET)
	sh ./scripts/package_macos_dmg.sh

package-dmg: dmg

clean:
	rm -f $(TARGET)
