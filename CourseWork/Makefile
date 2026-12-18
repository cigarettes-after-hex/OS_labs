CC = gcc
CFLAGS = -std=c11 -D_DEFAULT_SOURCE -O2 -Wall -Wextra -Wpedantic

TARGET = allocator_test
OBJECTS = main.o best_fit.o mckusick_karels.o

.PHONY: all clean test
all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $(TARGET)

main.o: main.c best_fit.h mckusick_karels.h
best_fit.o: best_fit.c best_fit.h
mckusick_karels.o: mckusick_karels.c mckusick_karels.h

test: $(TARGET)
	./$(TARGET)

clean:
	rm -f $(TARGET) $(OBJECTS)