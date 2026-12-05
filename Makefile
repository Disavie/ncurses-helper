CC     = cc
#CFLAGS = -std=c99 -Wall -Wno-deprecated-declarations
CFLAGS = -std=c99 -Wall -Wno-deprecated-declarations -g
LDLIBS = -lncurses

LIB    = libnchelper.a

.PHONY: all clean

all: prg

# link main with our library, then ncurses
prg: main.o $(LIB)
	$(CC) -o $@ main.o $(LIB) $(LDLIBS)

# pack nchelper.o into a static library
$(LIB): nchelper.o
	ar rcs $@ $^

# compile any .c into a .o
%.o: %.c nchelper.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f prg $(LIB) main.o nchelper.o
