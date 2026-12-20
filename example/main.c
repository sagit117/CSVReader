#include "csv_reader.h"
#include "reflect.h"
#include "arena_allocator.h"

#include <stdio.h>
#include <stdlib.h>

typedef struct {
    char* subject;
    int32_t priority;
    int32_t ba;
    int32_t sa;
    int32_t be;
    int32_t fe;
    int32_t qa;
} Task;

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

int main(void) {
    FILE *file = fopen("test.csv", "r");
    if (!file) {
        perror("Ошибка открытия файла");
        return 1;
    }

    Arena arena;
    if (!arena_init(&arena, 4096)) {
        fclose(file);
        return 1;
    }

    RefStruct task_meta = REF_STRUCT_DEF(Task, task_fields);
    
    Task **tasks = NULL; // Типизированный массив указателей на Task
    size_t task_count = 0;

    if (CSV_LOAD(file, &arena, &task_meta, map_col_field_index, ',', &tasks, &task_count)) {
        for (size_t i = 0; i < task_count; i++) {
            printf("[%zu] %s (prio: %d)\n", i, tasks[i]->subject, tasks[i]->priority);
        }
    }

    fclose(file);
    arena_destroy(&arena); // Одним вызовом очищает и массив tasks, и сами Task, и все строки subject
    return 0;
}