CC     = cc
CFLAGS = -std=c99 -Wall -Wno-deprecated-declarations -Isrc 
#CFLAGS = -std=c99 -Wall -Wno-deprecated-declarations -g -Isrc -fsanitize=address
LDLIBS = -lncursesw
#LDLIBS = -lasan -lncursesw 
TEST_LDLIBS = -lcriterion
SRC      = src/nchelper.c src/nchelper.h 
BIND     = bin/
TESTD    = tests/
EXAMPLED = examples/
LIB      = $(BIND)libnchelper.a
EXAMPLE_SRCS := $(wildcard $(EXAMPLED)*.c)
EXAMPLE_BINS := $(patsubst $(EXAMPLED)%.c,$(BIND)%,$(EXAMPLE_SRCS))
INSTALL_INC = ${HOME}/.local/include/
INSTALL_LIB = ${HOME}/.local/lib/

EXAMPLE_BINS = $(patsubst $(EXAMPLED)%.c,$(BIND)%, $(wildcard $(EXAMPLED)*.c))
TEST_BINS = $(patsubst $(TESTD)%.c,$(TESTD)bin/%, $(wildcard $(TESTD)*.c))

.PHONY: all clean examples tests lib

all: examples tests lib

install: lib
	cp ${LIB} ${INSTALL_LIB}
	cp src/nchelper.h ${INSTALL_INC}
	cp src/nch_dll.h ${INSTALL_INC}

tests: $(TEST_BINS)

$(TESTD)bin/%: $(TESTD)bin/%.o $(LIB)
	$(CC) -o $@ $^ $(LDLIBS) $(TEST_LDLIBS)

$(TESTD)bin/%.o: $(TESTD)%.c | $(TESTD)bin
	$(CC) $(CFLAGS) -c $< -o $@

examples: $(EXAMPLE_BINS)

$(BIND)%: $(BIND)%.o $(LIB)
	$(CC) -o $@ $< $(LIB) $(LDLIBS)

$(BIND)%.o: $(EXAMPLED)%.c
	$(CC)  $(CFLAGS) -c $< -o $@

lib: $(LIB)

$(LIB): $(BIND)nchelper.o $(BIND)nch_dll.o
	ar rcs $@ $^

$(BIND)nch_dll.o: src/nch_dll.c src/nch_dll.h
	$(CC)  $(CFLAGS) -c $< -o $@

$(BIND)nchelper.o: $(SRC)
	$(CC)  $(CFLAGS) -c $< -o $@

clean:
	rm -f $(BIND)*
	rm -f $(TESTD)$(BIND)*
