#define _POSIX_C_SOURCE 200809L
#include "csv_reader.h"
#include "arena_allocator.h"
#include "reflect.h"

#include <errno.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

// Вспомогательная функция для обрезки \r и \n
static void trim_newline(char *str, ssize_t len) {
    while (len > 0 && (str[len - 1] == '\n' || str[len - 1] == '\r')) {
        str[--len] = '\0';
    }
}

// Извлекает очередную ячейку из CSV-строки (изменяет буфер на месте)
// Возвращает NULL, когда строка закончилась
static char *next_csv_cell(char **cursor, char delimiter) {
    char *p = *cursor;
    if (!p) return NULL;

    // Случай 1: Поле в кавычках (может содержать разделители и экранированные "")
    if (*p == '"') {
        p++; // пропускаем открывающую кавычку
        char *start = p;
        char *dst = p;

        while (*p) {
            if (*p == '"') {
                if (*(p + 1) == '"') {
                    // Двойная кавычка "" -> превращаем в одну "
                    *dst++ = '"';
                    p += 2;
                } else {
                    // Закрывающая кавычка
                    p++;
                    break;
                }
            } else {
                *dst++ = *p++;
            }
        }
        *dst = '\0'; // завершаем очищенную строку

        // Пропускаем все до следующего разделителя или конца строки
        while (*p && *p != delimiter) p++;
        *cursor = (*p == delimiter) ? (p + 1) : NULL;
        return start;
    }

    // Случай 2: Обычное поле без кавычек
    // Быстрый поиск разделителя в обычной ячейке (Случай 2):
    char *start = p;
    char *delim_pos = strchr(p, delimiter);
    if (delim_pos) {
        *delim_pos = '\0';
        *cursor = delim_pos + 1;
    } else {
        *cursor = NULL;
    }
    return start;

    return start;
}

// Вспомогательная функция: пропускает ведущие пробелы и проверяет, не пустая ли ячейка
static const char *skip_whitespace(const char *s) {
    while (*s == ' ' || *s == '\t') {
        s++;
    }
    return s;
}

static bool parse_strict_int32(const char *str, int32_t *out_val) {
    char *endptr = NULL;
    errno = 0;
    long val = strtol(str, &endptr, 10);

    // 1. Не прочитано ни одной цифры (например, "abc")
    if (endptr == str) return false;

    // 2. Пропускаем хвостовые пробелы после числа (например, "42   ")
    while (*endptr == ' ' || *endptr == '\t') {
        endptr++;
    }

    // 3. После числа остались лишние символы (например, "42abc")
    if (*endptr != '\0') return false;

    // 4. Выход за пределы диапазона int32_t или переполнение long
    if (errno == ERANGE || val < INT32_MIN || val > INT32_MAX) {
        return false;
    }

    *out_val = (int32_t)val;
    return true;
}

// Подсчитывает количество кавычек '"' в диапазоне [str, str + len)
static size_t count_quotes(const char *str, size_t len) {
    size_t quotes = 0;
    const char *p = str;
    const char *end = str + len;

    while (p < end) {
        const char *found = memchr(p, '"', (size_t)(end - p));
        if (!found) break;
        quotes++;
        p = found + 1;
    }
    return quotes;
}

// Построчное чтение файла
void read_line(FILE *file, csv_row_handler_t on_row, void *user_data) {
    char *record = NULL;      // Основной буфер для целой CSV-записи
    size_t record_cap = 0;
    
    char *chunk = NULL;       // Временный буфер для дочитывания разорванных строк
    size_t chunk_cap = 0;

    ssize_t len;
    size_t counter = 0;

    while ((len = getline(&record, &record_cap, file)) != -1) {
        size_t total_len = (size_t)len;
        size_t quotes = count_quotes(record, total_len);

        // Если число кавычек нечетное — запись продолжается на следующих строках файла
        while (quotes % 2 != 0) {
            ssize_t next_len = getline(&chunk, &chunk_cap, file);
            if (next_len == -1) {
                // Дошли до конца файла, а кавычка так и не закрылась (битый CSV)
                break;
            }

            // Расширяем основной буфер record при необходимости
            size_t needed = total_len + (size_t)next_len + 1;
            if (needed > record_cap) {
                size_t new_cap = record_cap * 2;
                if (new_cap < needed) new_cap = needed;
                char *new_buf = realloc(record, new_cap);
                if (!new_buf) {
                    free(chunk);
                    free(record);
                    return; // Ошибка нехватки памяти
                }
                record = new_buf;
                record_cap = new_cap;
            }

            // Дописываем следующую строку в конец record (сохраняя внутренний \n ячейки!)
            memcpy(record + total_len, chunk, (size_t)next_len + 1);
            total_len += (size_t)next_len;
            quotes += count_quotes(chunk, (size_t)next_len);
        }

        // Обрезаем \r и \n только в самом конце склеенной записи
        trim_newline(record, (ssize_t)total_len);

        if (!on_row(counter, record, user_data)) {
            break;
        }
        counter++;
    }

    free(chunk);
    free(record);
}

bool parse_row_in_struct(char *row, char delimiter,
                         const int *col_to_field, size_t map_len,
                         void *struct_ptr, const RefStruct *meta, Arena *arena) {
    char *cursor = row;
    size_t col_idx = 0;
    char *cell = NULL;

    while ((cell = next_csv_cell(&cursor, delimiter)) != NULL) {
        // Если колонок в файле больше, чем в маппинге — игнорируем лишние
        if (col_idx >= map_len) {
            break;
        }

        int field_idx = col_to_field[col_idx];
        col_idx++;

        // Пропускаем колонки, помеченные как -1 (не нужны в структуре)
        if (field_idx < 0 || (size_t)field_idx >= meta->field_count) {
            continue;
        }

        const RefField *field = &meta->fields[field_idx];

        if (field->type == REF_STR_PTR) {
            char *arena_str = arena_strdup(arena, cell);
            if (!arena_str) return false;

            char **target_ptr = (char **)((char *)struct_ptr + field->offset);
            *target_ptr = arena_str;
        } else if (field->type == REF_INT32) { 
            const char *trimmed = skip_whitespace(cell);
            if (*trimmed == '\0') {
                continue; // Пустая ячейка -> оставляем 0
            }

            int32_t val = 0;
            if (!parse_strict_int32(trimmed, &val)) {
                fprintf(stderr, "Ошибка парсинга числа в колонке '%s': \"%s\"\n",
                        field->name, cell);
                return false;
            }

            int32_t *target_ptr = (int32_t *)((char *)struct_ptr + field->offset);
            *target_ptr = val;
        } else {
            // Остальные типы через reflect.h
            const char *trimmed = skip_whitespace(cell);
            if (*trimmed == '\0') continue;

            if (!ref_set_from_str(struct_ptr, field, trimmed)) {
                return false;
            }
        }
    }

    return true;
}

// Универсальный обработчик строки для ЛЮБОЙ структуры
static bool on_csv_row(size_t row_index, char *buf, void *user_data) {
    if (row_index == 0) return true; // Пропускаем заголовок

    CsvLoadContext *ctx = (CsvLoadContext *)user_data;

    // 1. Выделяем память под конкретную структуру (Task, User и т.д.) в арене
    void *record = arena_alloc(ctx->arena, ctx->meta->struct_size);
    if (!record) {
        ctx->has_error = true;
        return false;
    }
    memset(record, 0, ctx->meta->struct_size);

    // 2. Парсим строку в поля структуры (разрезая buf на месте и копируя строки в арену)
    if (!parse_row_in_struct(buf, ctx->delimiter, ctx->col_to_field, ctx->map_len,
                             record, ctx->meta, ctx->arena)) {
        ctx->has_error = true;
        return false;
    }

    // 3. Добавляем указатель в общий список
    if (!ptr_list_push(&ctx->list, ctx->arena, record)) {
        ctx->has_error = true;
        return false;
    }

    return true;
}

// Главный универсальный метод получения массива структур
bool csv_load_structs(FILE *file, Arena *arena, const RefStruct *meta,
                      const int *col_to_field, size_t map_len, char delimiter,
                      void *out_items, size_t *out_count) {
    CsvLoadContext ctx = {
        .arena = arena,
        .meta = meta,
        .col_to_field = col_to_field,
        .map_len = map_len,
        .delimiter = delimiter,
    };

    read_line(file, on_csv_row, &ctx);

    if (ctx.has_error) return false;

    *(void ***)out_items = ctx.list.items;
    *out_count = ctx.list.count;
    return true;
}