CC     = cc
#CFLAGS = -std=c99 -Wall -Wno-deprecated-declarations
CFLAGS = -std=c99 -Wall -Wno-deprecated-declarations -g -Isrc
LDLIBS = -lncurses
SRC      = src/nchelper.c src/nchelper.h
BIND     = bin/
TESTD    = tests/
EXAMPLED = examples/
LIB      = $(BIND)libnchelper.a
EXAMPLE_SRCS := $(wildcard $(EXAMPLED)*.c)
EXAMPLE_BINS := $(patsubst $(EXAMPLED)%.c,$(BIND)%,$(EXAMPLE_SRCS))

.PHONY: all clean examples tests lib

all: examples tests lib

tests: $(LIB)
	#to do

examples: $(EXAMPLE_BINS)

$(BIND)%: $(BIND)%.o $(LIB)
	$(CC) -o $@ $< $(LIB) $(LDLIBS)

$(BIND)%.o: $(EXAMPLED)%.c
	$(CC)  $(CFLAGS) -c $< -o $@

lib: $(LIB)

$(LIB): $(BIND)nchelper.o
	ar rcs $@ $<

$(BIND)nchelper.o: $(SRC)
	$(CC)  $(CFLAGS) -c $< -o $@

clean:
	rm -f $(BIND)*
