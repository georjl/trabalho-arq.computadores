CC = gcc
CFLAGS = -Wall -Wextra -std=c11 -Iinclude
TARGET = simulador_mips.exe
SRCS = src/main.c src/parser.c src/pipeline.c src/report.c
OBJS = $(SRCS:.c=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

src/%.o: src/%.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)