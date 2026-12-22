#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include "operations.h"

int main(int argc, char *argv[])
{
    if (argc < 4) {
        fprintf(stderr, "Укажите файл, команду и текст\n");
        return 1;
    }

    char *path = argv[1];
    char *cmd = argv[2];
    char *text = argv[3];

    if (strcmp(cmd, "-r") == 0) {
        if (argc != 5) {
            fprintf(stderr, "Для -r нужны строка поиска и замена\n");
            return 1;
        }
    } else if (strcmp(cmd, "-d") == 0 || strcmp(cmd, "-p") == 0 ||
               strcmp(cmd, "-s") == 0) {
        if (argc != 4) {
            fprintf(stderr, "Лишний аргумент\n");
            return 1;
        }
    } else {
        fprintf(stderr, "Неизвестная команда\n");
        return 1;
    }

    if ((cmd[1] == 'r' || cmd[1] == 'd') && text[0] == '\0') {
        fprintf(stderr, "Пустая строка поиска\n");
        return 1;
    }

    struct stat info;
    if (lstat(path, &info) != 0) {
        perror(path);
        return 1;
    }
    if (!S_ISREG(info.st_mode)) {
        fprintf(stderr, "Нужен обычный файл\n");
        return 1;
    }

    FILE *in = fopen(path, "r");
    if (in == NULL) {
        perror(path);
        return 1;
    }

    // Пишем в отдельный файл, чтобы при ошибке сохранить исходный.
    char temp[strlen(path) + 5];
    sprintf(temp, "%s.tmp", path);
    FILE *out = fopen(temp, "wx");
    if (out == NULL) {
        perror(temp);
        fclose(in);
        return 1;
    }

    int error = edit(in, out, cmd[1], text, argv[4]);
    if (fclose(in) != 0) {
        perror("Ошибка чтения");
        error = 1;
    }
    if (fclose(out) != 0) {
        perror("Ошибка записи");
        error = 1;
    }
    if (!error && chmod(temp, info.st_mode & 0777) != 0) {
        perror("Ошибка сохранения прав");
        error = 1;
    }
    if (!error && rename(temp, path) != 0) {
        perror("Ошибка замены файла");
        error = 1;
    }
    if (error)
        remove(temp);

    return error;
}
