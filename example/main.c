#include "csv_reader.h"
#include "reflect.h"

#include <stdio.h>

bool on_row(size_t row_index, const char *buf) {
    if (row_index == 4) {
        return false;
    }

    printf("%zu %s\n", row_index, buf);

    return true;
}

int main(void) {
    typedef struct {
        char* subject;
        int32_t priority;
        int32_t ba;
        int32_t sa;
        int32_t be;
        int32_t fe;
        int32_t qa;
    } Task;

    Task task = {0};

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

    static const RefStruct taskMeta = REF_STRUCT_DEF(task, task_fields);

    FILE *file = fopen("test.csv", "r");
    if (!file) {
        perror("Ошибка открытия файла");
        return 1;
    }

    // нужно сделать маппер заголовков структуры и таблицы

    // нужно в цикле добавлять задачи в массив, определить размер массива

    read_line(file, on_row);

    fclose(file);
    return 0;
}