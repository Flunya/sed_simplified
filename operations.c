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
            i += len;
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

    while (getline(&line, &size, in) != -1) {
        // Запоминаем перенос строки.
        size_t n = strlen(line);
        char *end = "";
        if (n > 0 && line[n - 1] == '\n') {
            n--;
            end = "\n";
            if (n > 0 && line[n - 1] == '\r') {
                n--;
                end = "\r\n";
            }
            line[n] = '\0';
        }

        if (cmd == 'r') {
            replace(out, line, text, replacement);
        } else if (cmd == 'd') {
            if (strstr(line, text) != NULL)
                continue;
            fputs(line, out);
        } else if (cmd == 'p') {
            fputs(text, out);
            fputs(line, out);
        } else if (cmd == 's') {
            fputs(line, out);
            fputs(text, out);
        }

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
