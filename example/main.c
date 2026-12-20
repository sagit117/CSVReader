#include "csv_reader.h"
#include "reflect.h"

#include <stdio.h>

// 1. нужно сделать маппер заголовков структуры и таблицы
// Как? Массив индексов col_index = RefField_index
static const int map_col_field_index[] = {
    -1,
    0,
    1,
    2,
    3,
    4,
    5,
    6
};

typedef struct {
    char* subject;
    int32_t priority;
    int32_t ba;
    int32_t sa;
    int32_t be;
    int32_t fe;
    int32_t qa;
} Task;

// Регистрация метаданных структуры
static const RefField task_fields[] = {
    REF_FIELD_STR_PTR(Task, subject),
    REF_FIELD_INT32(Task, priority),
    REF_FIELD_INT32(Task, ba),
    REF_FIELD_INT32(Task, sa),
    REF_FIELD_INT32(Task, be),
    REF_FIELD_INT32(Task, fe),
    REF_FIELD_INT32(Task, qa),
};

bool on_row(size_t row_index, const char *buf) {
    if (row_index > 0) {
        Task task = {0};
        // RefStruct taskMeta = REF_STRUCT_DEF(Task, task_fields);

        parse_row_in_struct(buf, map_col_field_index, &task, task_fields);

        printf("%s\n", task.subject);
    }

    return true;
}

int main(void) {
    FILE *file = fopen("test.csv", "r");
    if (!file) {
        perror("Ошибка открытия файла");
        return 1;
    }

    // нужно в цикле добавлять задачи в арену
    read_line(file, on_row);

    fclose(file);
    return 0;
}