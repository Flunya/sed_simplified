#include <stdlib.h>
#include <string.h>
#include "operations.h"

static void replace(FILE *out, char *line, char *old, char *replacement)
{
    size_t len = strlen(old);
    char *pos = strstr(line, old);

    while (pos != NULL) {
        // Записываем текст до совпадения и саму замену.
        *pos = '\0';
        fputs(line, out);
        fputs(replacement, out);
        line = pos + len;
        pos = strstr(line, old);
    }
    fputs(line, out);
}

int edit(FILE *in, FILE *out, char cmd, char *text, char *replacement)
{
    char *line = NULL;
    size_t size = 0;

    while (getline(&line, &size, in) != -1) {
        // Отделяем перевод строки. У последней строки его может не быть.
        size_t n = strlen(line);
        char *end = "";
        if (n > 0 && line[n - 1] == '\n') {
            end = "\n";
            n--;
            if (n > 0 && line[n - 1] == '\r') {
                end = "\r\n";
                n--;
            }
            line[n] = '\0';
        }

        switch (cmd) {
        case 'r':
            replace(out, line, text, replacement);
            break;
        case 'd':
            if (strstr(line, text) != NULL)
                continue;  // Пропускаем всю строку вместе с переносом.
            fputs(line, out);
            break;
        case 'p':
            fputs(text, out);
            fputs(line, out);
            break;
        case 's':
            fputs(line, out);
            fputs(text, out);
            break;
        }

        fputs(end, out);
        if (ferror(out)) {
            fprintf(stderr, "Ошибка записи\n");
            free(line);
            return 1;
        }
    }

    free(line);
    if (ferror(in) || !feof(in)) {
        fprintf(stderr, "Ошибка чтения\n");
        return 1;
    }
    return 0;
}
