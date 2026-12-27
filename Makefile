CC = gcc
SRC = src
INC = include
BUILD = build

CPPFLAGS = -I$(INC)
CCFLAGS = -std=c11 -Wall -pedantic
LDLIBS = -lm

.PHONY: clean

main: ./test/main.c ./$(BUILD)/bignum.o
	$(CC) $(CCFLAGS) $(CPPFLAGS) ./test/main.c ./build/bignum.o -o main

$(BUILD)/bignum.o: ./$(SRC)/bignum.c ./$(INC)/bignum.h
	$(CC) $(CCFLAGS) $(CPPFLAGS) $(LDLIBS) -DDEBUG ./src/bignum.c -c -o $(BUILD)/bignum.o

clean:
	rm -rf ./main ./$(BUILD)/*
