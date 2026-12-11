# O codigo (src/ e include/) fica na pasta acima deste Makefile
ROOT = ..

CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -I$(ROOT)/include
TARGET = simulador_mips
SRCS = $(ROOT)/src/main.c $(ROOT)/src/parser.c $(ROOT)/src/pipeline.c $(ROOT)/src/report.c
OBJS = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

$(ROOT)/src/%.o: $(ROOT)/src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean