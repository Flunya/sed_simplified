CC = gcc
TARGET = sed_simplified
SOURCES = main.c operations.c
OBJECTS = $(SOURCES:.c=.o)
CFLAGS = -Wall -Wextra -std=gnu11

.PHONY: all clean test

all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(LDFLAGS) $(OBJECTS) -o $(TARGET)

%.o: %.c operations.h
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)

SHELL = /bin/bash
.ONESHELL:
test: all
	@set -e
	dir=$$(mktemp -d ./test.XXXXXX)
	trap 'rm -rf "$$dir"' EXIT
	file="$$dir/input"

	# Первые два аргумента — исходный текст и ожидаемый результат.
	check() {
	    printf '%b' "$$1" > "$$file"
	    printf '%b' "$$2" > "$$dir/expected"
	    shift 2
	    ./$(TARGET) "$$file" "$$@"
	    diff -u "$$dir/expected" "$$file"
	}

	check 'aba' 'aabaa' -r a aa
	check 'aaaaa' 'XXa' -r aa X
	check 'old Old\n' ' Old\n' -r old ''
	check 'a.*()b' 'a!b' -r '.*()' '!'
	check 'abc\n' 'abc\n' -r x y
	check 'abc\nxyz\nabc' 'xyz\n' -d abc
	check 'a\n\nb' '>a\n>\n>b' -p '>'
	check 'a\n\nb' 'a!\n!\nb!' -s '!'
	check '' '' -p X
	check '' '' -s X

	# При ошибке программа должна вернуть 1 и сохранить файл.
	printf 'abc\n' > "$$file"
	cp "$$file" "$$dir/expected"
	reject() {
	    code=0
	    ./$(TARGET) "$$file" "$$@" 2>/dev/null || code=$$?
	    test "$$code" = 1
	    diff -u "$$dir/expected" "$$file"
	}
	reject -r '' X
	reject -d ''
	# Ограничение записи действует только внутри скобок.
	(trap '' XFSZ; ulimit -f 0; reject -s X)
	echo "Все проверки пройдены"
