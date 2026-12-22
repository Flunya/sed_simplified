#!/bin/sh
# Запуск из каталога проекта после компиляции программы.
set -eu
dir=$(mktemp -d ./test.XXXXXX)
trap 'rm -rf "$dir"' EXIT
file="$dir/input file.txt"
count=0

check() {
    count=$((count + 1))
    printf '%b' "$1" > "$file"
    printf '%b' "$2" > "$dir/expected"
    shift 2
    ./sed_simplified "$file" "$@"
    if ! diff -u "$dir/expected" "$file"; then
        echo "Ошибка в тесте $count ($*)" >&2
        exit 1
    fi
}

reject() {
    count=$((count + 1))
    printf 'без изменений\n' > "$file"
    cp "$file" "$dir/expected"
    code=0
    ./sed_simplified "$file" "$@" 2>"$dir/error" || code=$?
    if [ "$code" -ne 1 ] || [ ! -s "$dir/error" ]; then
        echo "Тест $count ожидал ошибку ($*)" >&2
        exit 1
    fi
    diff -u "$dir/expected" "$file"
}

check 'old old\nOld\n' 'new new\nOld\n' -r old new
check 'aaaaa' 'XXa' -r aa X
check 'a' 'aaa' -r a aaa
check 'до.*()после' 'до!после' -r '.*()' '!'
check 'кот и Кот\n' 'пёс и Кот\n' -r кот пёс
check 'abcd' 'ad' -r bc ''
check 'вот текст\nтекст\nещё' 'ещё' -d 'текст'
check 'первый\n\nпоследний' 'первый\n\n' -d 'последний'
reject -d ''
check 'a\n\nb' '> a\n> \n> b' -p '> '
check 'a\n\nb' 'a!\n!\nb!' -s '!'
check 'x\r\n\r\ny\n' 'x конец\r\n конец\r\ny конец\n' -s ' конец'
check '' '' -p X
check '' '' -s X
check 'a\n' 'a\n' -r b c
check '\n' 'начало: \n' -p 'начало: '
reject -r '' X
reject -r old
reject -d word extra
reject -p
reject -x abc
reject
check 'aba' 'aabaa' -r a aa
check '' '' -d x
check '' '' -r a b
check 'a\nb\n' 'a\nb\n' -d z
check 'abc\n' 'abc\n' -p ''
check 'abc\n' 'abc\n' -s ''

# Символ переноса не должен участвовать в поиске.
newline='
'
check 'a\nb' 'a\nb' -r "$newline" X
check 'a\nb' 'a\nb' -d "$newline"

# Строка длиной больше обычного фиксированного буфера.
count=$((count + 1))
awk 'BEGIN {for(i=0;i<100000;i++) printf "a"}' > "$file"
cp "$file" "$dir/expected"
printf '!' >> "$dir/expected"
./sed_simplified "$file" -s '!'
diff -u "$dir/expected" "$file"

# Linux/WSL. Запрещаем запись данных только дочернему процессу.
# Игнорируем SIGXFSZ, чтобы программа получила ошибку записи.
count=$((count + 1))
printf 'original\n' > "$file"
cp "$file" "$dir/expected"
code=0
message=$(bash -c 'trap "" XFSZ; ulimit -f 0 || exit 2; exec ./sed_simplified "$1" -s X' sh "$file" 2>&1) || code=$?
if [ "$code" -ne 1 ] || [ -z "$message" ]; then
    echo "Ошибка при проверке отказа записи" >&2
    exit 1
fi
diff -u "$dir/expected" "$file"
echo "Пройдено тестов: $count"
