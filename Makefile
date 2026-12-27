CC = gcc
SRC = src
INC = include
BUILD = build

CPPFLAGS = -I$(INC)
CCFLAGS = -std=c11 -Wall -pedantic
LDLIBS = -lm

.PHONY: clean

main: ./test/main.c ./$(BUILD)/bignum.o
	$(CC) $(CCFLAGS) $(CPPFLAGS) ./test/main.c ./build/bignum.o -o main $(LDLIBS)

$(BUILD)/bignum.o: ./$(SRC)/bignum.c ./$(INC)/bignum.h
	$(CC) $(CCFLAGS) $(CPPFLAGS) -DDEBUG ./src/bignum.c -c -o $(BUILD)/bignum.o $(LDLIBS) 

clean:
	rm -rf ./main ./$(BUILD)/*
