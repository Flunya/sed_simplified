#include <stdlib.h>
#include <string.h>
#include "operations.h"

static void replace(FILE *out, char *line, char *old, char *replacement)
{
    size_t len = strlen(old);
    size_t i = 0;

    while (line[i] != '\0') {
        if (strncmp(&line[i], old, len) == 0) {
            fputs(replacement, out);
            i += len;  // Пропускаем совпадение целиком.
        } else {
            fputc(line[i], out);
            i++;
        }
    }
}

int edit(FILE *in, FILE *out, char cmd, char *text, char *replacement)
{
    char *line = NULL;
    size_t size = 0;
    ssize_t n;

    while ((n = getline(&line, &size, in)) != -1) {
        const char *end = "";
        if (n >= 2 && line[n - 2] == '\r' && line[n - 1] == '\n') {
            end = "\r\n";
            line[n - 2] = '\0';
        } else if (n > 0 && line[n - 1] == '\n') {
            end = "\n";
            line[n - 1] = '\0';
        }

        if (cmd == 'd' && strstr(line, text) != NULL)
            continue;

        if (cmd == 'p')
            fputs(text, out);

        if (cmd == 'r')
            replace(out, line, text, replacement);
        else
            fputs(line, out);

        if (cmd == 's')
            fputs(text, out);

        fputs(end, out);
        if (ferror(out))
            break;
    }

    free(line);
    if (ferror(out)) {
        fprintf(stderr, "Ошибка записи\n");
        return 1;
    }
    if (ferror(in) || !feof(in)) {
        fprintf(stderr, "Ошибка чтения\n");
        return 1;
    }
    return 0;
}
