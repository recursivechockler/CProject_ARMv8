# Top-level Makefile

CC      := gcc
CFLAGS  := -std=gnu17 -g \
            -D_POSIX_SOURCE -D_DEFAULT_SOURCE \
            -Wall -Werror

AS_INCLUDE  := -Iassembler/include
EMU_INCLUDE := -Iemulator/include

# Assembler (in assembler/src/)
AS_SRCS   := \
    assembler/src/main.c       \
    assembler/src/passes.c     \
    assembler/src/tokenizer.c  \
    assembler/src/parser.c     \
    assembler/src/encoder.c    \
    assembler/src/symtab.c     \
    assembler/src/writer.c
AS_OBJS   := $(AS_SRCS:.c=.o)
AS_TARGET := assembler/assemble

# Emulator (in emulator/src/)
EMU_SRCS   := \
    emulator/src/main.c    \
    emulator/src/loader.c  \
    emulator/src/state.c   \
    emulator/src/decode.c  \
    emulator/src/execute.c
# We'll strip the path so these compile to main.o, etc.
EMU_OBJS   := $(EMU_SRCS:.c=.o)
EMU_TARGET := emulator/emulate

.PHONY: all clean run

all: $(AS_TARGET) $(EMU_TARGET)

# --------------------------------------------------
# Build assembler
$(AS_TARGET): $(AS_OBJS)
	$(CC) $(CFLAGS) $(AS_INCLUDE) -o $@ $^

# Compile assembler .c → .o
assembler/src/%.o: assembler/src/%.c
	$(CC) $(CFLAGS) $(AS_INCLUDE) -c $< -o $@

# --------------------------------------------------
# Build emulator
$(EMU_TARGET): $(EMU_OBJS)
	$(CC) $(CFLAGS) $(EMU_INCLUDE) -o $@ $^

# Compile emulator .c → .o
emulator/src/%.o: emulator/src/%.c
	$(CC) $(CFLAGS) $(EMU_INCLUDE) -c $< -o $@

# --------------------------------------------------
# Convenience: from .s → .bin via GNU tools
%.o: %.s
	aarch64-linux-gnu-as $< -o $@

%.elf: %.o
	aarch64-linux-gnu-ld $< -o $@

%.bin: %.elf
	aarch64-linux-gnu-objcopy -O binary $< $@

# --------------------------------------------------
# Example run: make run PROG=hello
run: PROG ?= hello
run: $(PROG).bin
	./$(EMU_TARGET) $(PROG).bin

# --------------------------------------------------
clean:
	rm -f $(AS_TARGET) $(AS_OBJS) $(EMU_TARGET) $(EMU_OBJS) \
	      *.o *.elf *.bin
