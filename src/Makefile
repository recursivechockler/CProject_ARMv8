# src/Makefile

CC      := gcc
CFLAGS  := -std=gnu17 -g \
            -D_POSIX_SOURCE -D_DEFAULT_SOURCE \
            -Wall -Werror

# We need to include headers under src/emulator/include
INCLUDE := -Iemulator/include

.PHONY: all clean run

all: assemble emulate

# --------------------------------------------------
# Part II stub (assembler)
assemble:
	$(CC) $(CFLAGS) assembler/assemble.c -o assemble

# --------------------------------------------------
# Part I emulator

# emulator object files
EMU_OBJS := main.o loader.o state.o decode.o execute.o

# Link them into ./emulate
emulate: $(EMU_OBJS)
	$(CC) $(CFLAGS) $(INCLUDE) -o emulate $(EMU_OBJS)

# Compile main.c
main.o: emulator/src/main.c emulator/include/loader.h emulator/include/execute.h
	$(CC) $(CFLAGS) $(INCLUDE) -c emulator/src/main.c -o main.o

# Compile loader.c
loader.o: emulator/src/loader.c emulator/include/loader.h emulator/include/state.h
	$(CC) $(CFLAGS) $(INCLUDE) -c emulator/src/loader.c -o loader.o

# Compile state.c
state.o: emulator/src/state.c emulator/include/state.h
	$(CC) $(CFLAGS) $(INCLUDE) -c emulator/src/state.c -o state.o

# Compile decode.c
decode.o: emulator/src/decode.c emulator/include/decode.h
	$(CC) $(CFLAGS) $(INCLUDE) -c emulator/src/decode.c -o decode.o

# Compile execute.c
execute.o: emulator/src/execute.c emulator/include/decode.h emulator/include/state.h
	$(CC) $(CFLAGS) $(INCLUDE) -c emulator/src/execute.c -o execute.o

# --------------------------------------------------
clean:
	rm -f assemble emulate *.o *.elf *.bin

# --------------------------------------------------
# Automatically turn .s into a flat .bin

# If you type “make foo.bin” and foo.s exists, do this:
%.o: %.s
	aarch64-linux-gnu-as $< -o $@

%.elf: %.o
	aarch64-linux-gnu-ld $< -o $@

%.bin: %.elf
	aarch64-linux-gnu-objcopy -O binary $< $@

# Example “run” target:
#    make run PROG=hello
run: $(PROG).bin
	./emulate $(PROG).bin