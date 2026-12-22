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
    char *option = argv[2];
    char *text = argv[3];

    if (strlen(option) != 2 || option[0] != '-' || strchr("rdps", option[1]) == NULL) {
        fprintf(stderr, "Неизвестная команда\n");
        return 1;
    }

    char cmd = option[1];
    int expected = 4;
    if (cmd == 'r')
        expected = 5;

    if (argc != expected) {
        fprintf(stderr, "Неверное число аргументов\n");
        return 1;
    }
    if ((cmd == 'r' || cmd == 'd') && text[0] == '\0') {
        fprintf(stderr, "Пустая строка поиска\n");
        return 1;
    }

    char *replacement = NULL;
    if (cmd == 'r')
        replacement = argv[4];

    struct stat info;
    if (lstat(path, &info) != 0) {
        perror(path);
        return 1;
    }
    if (!S_ISREG(info.st_mode)) {
        fprintf(stderr, "Нужен обычный файл\n");
        return 1;
    }

    FILE *in = fopen(path, "r+");
    if (in == NULL) {
        perror(path);
        return 1;
    }

    char temp[strlen(path) + 5];
    sprintf(temp, "%s.tmp", path);
    FILE *out = fopen(temp, "wx");
    if (out == NULL) {
        perror(temp);
        fclose(in);
        return 1;
    }

    int error;
    // Сохраняем права файла.
    if (fchmod(fileno(out), info.st_mode & 0777) != 0) {
        perror("Ошибка установки прав");
        error = 1;
    } else {
        error = edit(in, out, cmd, text, replacement);
    }

    if (fclose(in) != 0) {
        perror("Ошибка чтения");
        error = 1;
    }
    if (fclose(out) != 0) {
        perror("Ошибка записи");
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
