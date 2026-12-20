#include "csv_reader.h"
#include "reflect.h"

#include <stddef.h>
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
void read_line(FILE *file, csv_row_handler_t on_row) {
    char *line = NULL; // Обязательно NULL для первоначального выделения памяти
    size_t cap = 0;    // Текущая вместимость буфера (управляется внутри getline)
    ssize_t len;       // Количество реально прочитанных символов
    size_t counter = 0;

    // Читаем построчно до конца файла (getline вернет -1 при EOF или ошибке)
    while ((len = getline(&line, &cap, file)) != -1) {
        trim_newline(line, len);

        if (!on_row(counter, line)) {
            break;
        }
        counter++;
    }
    
    // Освобождаем память ОДИН раз после завершения цикла
    free(line);
}

void parse_row_in_struct(const char *row, const int *map_col_field_index, void *data, const RefField *fields) {
    // printf("%s\n", row);

    ref_set_from_str(data, &fields[0], row);
}