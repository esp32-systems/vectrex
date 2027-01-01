# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      Makefile
#       Purpose :   Runs the tests of the machine, and of gamepads
#       Date :      28th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
# *******************************************************************************************
# *******************************************************************************************
#
#       The emulator has to have been built.
#
INCLUDES = $(patsubst %,-I%,$(wildcard ../../components/*/include)) -I../../components/include $(patsubst %,-I%,$(wildcard ../../shared/systems/*/include) ../../shared/parts/6809/include ../../shared/parts/6522/include)

test: build/gamepad
	build/gamepad
	python3 run.py

build/gamepad: gamepad.c ../../vectrex/input.c
	mkdir -p build
	$(CC) -O1 -Wall -Werror -DRUNTIME $(INCLUDES) -o $@ gamepad.c

clean:
	rm -rf build
