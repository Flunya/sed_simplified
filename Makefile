CC = gcc
TARGET = sed_simplified
SOURCES = main.c operations.c
OBJECTS = $(SOURCES:.c=.o)
CFLAGS = -Wall -Wextra -std=gnu11

.PHONY: all clean test

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(OBJECTS) -o $(TARGET) $(LDFLAGS)

%.o: %.c operations.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)

SHELL = /bin/bash
.ONESHELL:
test: all
	@set -e
	file=$$(mktemp ./test.XXXXXX)
	trap 'rm -f "$$file"' EXIT

	./$(TARGET) "$$file" -p X
	test ! -s "$$file"
	./$(TARGET) "$$file" -s X
	test ! -s "$$file"

	printf 'aaaaa\n.*()' > "$$file"
	./$(TARGET) "$$file" -r aa X
	printf 'XXa\n.*()' | diff - "$$file"
	./$(TARGET) "$$file" -r '.*()' Y
	printf 'XXa\nY' | diff - "$$file"

	printf 'aba\n\nOld' > "$$file"
	./$(TARGET) "$$file" -r a aa
	printf 'aabaa\n\nOld' | diff - "$$file"

	./$(TARGET) "$$file" -r old X
	printf 'aabaa\n\nOld' | diff - "$$file"

	./$(TARGET) "$$file" -r aa ''
	printf 'b\n\nOld' | diff - "$$file"

	./$(TARGET) "$$file" -d b
	printf '\nOld' | diff - "$$file"

	./$(TARGET) "$$file" -p '>'
	printf '>\n>Old' | diff - "$$file"

	./$(TARGET) "$$file" -s '!'
	printf '>!\n>Old!' | diff - "$$file"

	# При ошибке файл не меняется.
	reject() {
	    code=0
	    ./$(TARGET) "$$file" "$$@" 2>/dev/null || code=$$?
	    test "$$code" = 1
	    printf '>!\n>Old!' | diff - "$$file"
	}
	reject -r '' X
	reject -d ''
	(trap '' XFSZ; ulimit -f 0; reject -s X)
	echo "Все тесты пройдены"
