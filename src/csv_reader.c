#include "csv_reader.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Вспомогательная функция для обрезки \r и \n
static void trim_newline(char *str, ssize_t len) {
    while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r')) {
        str[--len] = '\0';
    }
}

// Построчное чтение файла
void read_line(FILE *file) {
    char *line = NULL; // Обязательно NULL для первоначального выделения памяти
    size_t cap = 0;    // Текущая вместимость буфера (управляется внутри getline)
    ssize_t len;       // Количество реально прочитанных символов

    // Читаем построчно до конца файла (getline вернет -1 при EOF или ошибке)
    while ((len = getline(&line, &cap, file)) != -1) {
        trim_newline(line, len);

        csv_parse(line);
    }

    // Освобождаем память ОДИН раз после завершения цикла
    free(line);
}

static void csv_parse(const char *buf) {
    // Обработка прочитанной строки из buf
    printf("%s", buf);
}