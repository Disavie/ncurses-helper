# includes and libs
LIBS = lncurses 

#CFLAGS   = -g -std=c99 -pedantic -Wall -O0 ${INCS} ${CPPFLAGS}
CFLAGS   = -std=c99 -pedantic -Wall -Wno-deprecated-declarations -Os 
LDFLAGS  = ${LIBS}
SRC = main.c nchelper.c
OBJ = ${SRC:.c=.o}

all: prg

.c.o:
	${CC} -c ${CFLAGS} $<

${OBJ}: nchelper.h 


prg: ${OBJ}
	${CC} -o $@ ${OBJ} ${LDFLAGS}

clean:
	rm -f prg ${OBJ} 

dist: clean
	rm -rf prg
	rm *.o
