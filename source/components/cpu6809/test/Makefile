# *******************************************************************************************
# *******************************************************************************************
#
#       Name :      Makefile
#       Purpose :   Tests for the 6809 emulation, run on the host. Needs gcc and Python 3.
#       Date :      16th December 2026
#       Author :    Paul Robson (paul@robsons.org.uk) and claude.ai
#
#       make        : the functional tests (func.asm, self checking), the cycles of every
#                     instruction and addressing mode against lwasm's, the interrupt and halt
#                     lines and two CPUs at once, the cycle that each access is in, and the disassembler
#                     against lwasm.
#       make assemble : make func.hex, cyc.hex and their listings again, which are here already. Needs
#                     lwasm (lwtools).
#
# *******************************************************************************************
# *******************************************************************************************

LIB = ../..
BUILD = build
CPU = $(LIB)/cpu6809
CC = gcc
CFLAGS = -O2 -Wall -Werror -DRUNTIME -I$(CPU)/include -I$(LIB)/common/include
SOURCES = $(CPU)/src/cpu_lines.c $(CPU)/src/cpu_tables.c $(CPU)/src/cpu_disassembler.c
ASM = lwasm --6809 -f ihex

all: $(BUILD)/harness $(BUILD)/disasm
	$(BUILD)/harness run func.hex
	$(BUILD)/harness cycles cyc.hex cyc.lst
	$(BUILD)/harness lines
	$(BUILD)/harness times
	python3 disasm.py $(BUILD)/disasm func.hex func.lst
	python3 disasm.py $(BUILD)/disasm cyc.hex cyc.lst

assemble:
	$(ASM) -o func.hex --list=func.lst func.asm
	python3 gencyc.py > $(BUILD)/cyc.asm
	$(ASM) -o cyc.hex --list=cyc.lst $(BUILD)/cyc.asm

$(BUILD)/%: %.c $(CPU)/include/*.h $(SOURCES)
	mkdir -p $(BUILD)
	$(CC) $(CFLAGS) $< $(SOURCES) -o $@

clean:
	rm -rf $(BUILD)

.PHONY: all assemble clean
