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
    if ! cmp "$dir/expected" "$file"; then
        echo "Ошибка в тесте $count ($*)" >&2
        exit 1
    fi
}

reject() {
    count=$((count + 1))
    printf 'без изменений\n' > "$file"
    cp "$file" "$dir/expected"
    if ./sed_simplified "$file" "$@" 2>"$dir/error"; then
        echo "Тест $count ожидал ошибку ($*)" >&2
        exit 1
    fi
    cmp "$dir/expected" "$file"
}

check 'old old\nOld\n' 'new new\nOld\n' -r old new
check 'aaaaa' 'XXa' -r aa X
check 'a' 'aaa' -r a aaa
check 'до.*()после' 'до!после' -r '.*()' '!'
check 'кот и Кот\n' 'пёс и Кот\n' -r кот пёс
check 'abcd' 'ad' -r bc ''
check 'вот текст\nтекст\nещё' 'ещё' -d 'текст'
check 'первый\n\nпоследний' 'первый\n\n' -d 'последний'
check 'a\n\n' '' -d ''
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
echo "Пройдено тестов: $count"
