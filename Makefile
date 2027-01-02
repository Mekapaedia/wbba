.POSIX:
.SUFFIXES: .c .o

CC ?= cc
AR ?= ar

CFLAGS = -Os -DWBBA_USE_SIZE_T -Wall -Wextra -std=c89 -pedantic
LDFLAGS =

EXE=test
TEST_SRC = src/test/test.c
TEST_OBJ = $(TEST_SRC:.c=.o)

LIB=wbba.a
LIB_SRC = src/wbba.c
LIB_OBJ = $(LIB_SRC:.c=.o)

all: $(EXE)

tests: $(EXE)
	./$(EXE)

$(EXE): $(TEST_OBJ) $(LIB)
	$(CC) $(LDFLAGS) -o $@ $^

$(LIB): $(LIB_OBJ)
	$(AR) rcs $@ $^

.c.o:
	$(CC) $(CFLAGS) -Iinclude -o $@ -c $<

clean:
	rm -rf $(EXE) $(LIB) $(TEST_OBJ) $(LIB_OBJ)
