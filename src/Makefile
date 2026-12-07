CC = riscv64-unknown-elf-gcc
OBJCOPY = riscv64-unknown-elf-objcopy
CFLAGS = -O2 -Wall -march=rv32im_zicsr -mabi=ilp32
LDFLAGS = -nostartfiles -nostdlib -T link.lds

OBJS = startup.o main.o tetris.o display.o menu.o mem.o

all: tetris.bin

tetris.elf: $(OBJS)
	$(CC) $(CFLAGS) $(LDFLAGS) -o $@ $(OBJS) -lgcc

tetris.bin: tetris.elf
	$(OBJCOPY) -O binary $< $@

mem.o: mem.c
	$(CC) $(CFLAGS) -fno-builtin -fno-tree-loop-distribute-patterns -c $< -o $@

%.o: %.S
	$(CC) $(CFLAGS) -c $< -o $@

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f *.o tetris.elf tetris.bin