#ifndef CSV_READER_H
#define CSV_READER_H

#define _POSIX_C_SOURCE 200809L // Обязательно до #include <stdio.h> при строгом стандарте (-std=c11)
#include <stdio.h>

#include "reflect.h"
#include "arena_allocator.h"

// Контекст, который передается в колбэк on_row
typedef struct {
    Arena *arena;
    const RefStruct *meta;    // Описание целевой структуры (размер + поля)
    const int *col_to_field;  // Маппинг колонок
    size_t map_len;           // Длина массива col_to_field
    char delimiter;           // Разделитель CSV (например, ',' или ';')
    PtrList list;             // Накапливаемый результат
    bool has_error;
} CsvLoadContext;

// Типобезопасный макрос-обертка для удобного вызова
#define CSV_LOAD(file, arena, meta_ptr, map, delimiter, out_typed_ptr, out_count_ptr) \
    ((void)sizeof(**(out_typed_ptr)), \
     csv_load_structs((file), (arena), (meta_ptr), (map), \
                      sizeof(map) / sizeof((map)[0]), (delimiter), \
                      (void *)(out_typed_ptr), (out_count_ptr)))

// Определяем сигнатуру функции-хандлера:
// - row_index: номер текущей строки (начиная с 0)
// - buf: указатель на прочитанную строку
// Возвращает true для продолжения чтения, false — для досрочной остановки.
// Добавляем void *user_data в сигнатуру колбэка
typedef bool (*csv_row_handler_t)(size_t row_index, char *buf, void *user_data);

void read_line(FILE *file, csv_row_handler_t on_row, void *user_data);
bool parse_row_in_struct(char *row, char delimiter,
                         const int *col_to_field, size_t map_len,
                         void *struct_ptr, const RefStruct *meta, Arena *arena);

// Универсальный обработчик строки для ЛЮБОЙ структуры
// Главный универсальный метод получения массива структур
bool csv_load_structs(FILE *file, Arena *arena, const RefStruct *meta,
                      const int *col_to_field, size_t map_len, char delimiter,
                      void *out_items, size_t *out_count);

#endif // CSV_READER_H