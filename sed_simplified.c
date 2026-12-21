#define _POSIX_C_SOURCE 200809L
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Заменяем все вхождения в одной строке
void replace(FILE *out, char *line, char *old, char *newText)
{
    char *pos = strstr(line, old);

    while (pos != NULL) {
        *pos = '\0';              // оставляем текст до совпадения
        fputs(line, out);
        fputs(newText, out);
        line = pos + strlen(old); // идём дальше по исходной строке
        pos = strstr(line, old);
    }
    fputs(line, out);
}

int main(int argc, char *argv[])
{
    if (argc < 4) {
        fprintf(stderr, "Укажи файл, команду и текст\n");
        return 1;
    }

    char *cmd = argv[2];
    char *text = argv[3];
    if (strcmp(cmd, "-r") != 0 && strcmp(cmd, "-d") != 0 &&
        strcmp(cmd, "-p") != 0 && strcmp(cmd, "-s") != 0) {
        fprintf(stderr, "Неизвестная команда\n");
        return 1;
    }

    if (strcmp(cmd, "-r") == 0) {
        if (argc != 5 || text[0] == '\0') {
            fprintf(stderr, "Для -r нужны непустой текст поиска и замена\n");
            return 1;
        }
    } else if (argc != 4) {
        fprintf(stderr, "Лишний аргумент\n");
        return 1;
    }

    FILE *in = fopen(argv[1], "r");
    if (in == NULL) {
        perror(argv[1]);
        return 1;
    }

    // Например, для input.txt создаём input.txt.tmp
    char temp[strlen(argv[1]) + 5];
    sprintf(temp, "%s.tmp", argv[1]);
    FILE *out = fopen(temp, "wx"); // не затираем существующий файл
    if (out == NULL) {
        perror(temp);
        fclose(in);
        return 1;
    }

    char *line = NULL;
    size_t size = 0;
    while (getline(&line, &size, in) != -1) {
        if (strcmp(cmd, "-r") == 0) {
            replace(out, line, text, argv[4]);
        } else if (strcmp(cmd, "-d") == 0) {
            if (strstr(line, text) == NULL)
                fputs(line, out);
        } else if (strcmp(cmd, "-p") == 0) {
            fputs(text, out);
            fputs(line, out);
        } else {
            // Вставляем суффикс перед переводом строки
            size_t i = strlen(line);
            if (i > 0 && line[i - 1] == '\n') {
                i--;
                if (i > 0 && line[i - 1] == '\r')
                    i--;
            }
            fwrite(line, 1, i, out);
            fputs(text, out);
            fputs(line + i, out);
        }
    }

    free(line);
    int error = !feof(in) || ferror(in) || ferror(out);
    fclose(in);
    if (fclose(out) != 0 || error) {
        fprintf(stderr, "Ошибка чтения или записи\n");
        remove(temp);
        return 1;
    }

    if (rename(temp, argv[1]) != 0) {
        perror("rename");
        remove(temp);
        return 1;
    }
    return 0;
}
