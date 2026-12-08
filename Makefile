# app-dice
#
#   make                    build the loadable app: build/dice.app.elf
#   make install SLOT=0     write it to the Sticky (apps slot 0)
#   make APP_LANG=en        English UI (default: German)
#   make test               host-side unit tests of the core
#   make check-symbols      fail if the app needs symbols the host does not provide

APP     := dice
SRCS    := src/main.c src/dice_core.c
SDK_UI  := 1
SLOT    ?= 0
SDK_DIR ?= ../sdk
include $(SDK_DIR)/mk/app.mk

HOSTCC := cc -std=c11 -Wall -Wextra -Werror -fsanitize=address,undefined -g

test: build/test_dice_core
	./build/test_dice_core

build/test_dice_core: test/test_dice_core.c src/dice_core.c src/dice_core.h
	@mkdir -p build
	$(HOSTCC) -Isrc -o $@ test/test_dice_core.c src/dice_core.c

.PHONY: test
