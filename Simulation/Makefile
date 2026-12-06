CC = gcc
CFLAGS = -O2 -Wall
LDFLAGS =

OBJS = simulator_main.o tetris.o sound.o menu.o
TARGET = tetris_sim

all: $(TARGET)

$(TARGET): $(OBJS)
	gcc $(CFLAGS) -o $@ $(OBJS) $(LDFLAGS)

%.o: %.c
	gcc $(CFLAGS) -c $< -o $@

clean:
	rm -f *.o $(TARGET)