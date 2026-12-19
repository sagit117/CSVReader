#ifndef CSV_READER_H
#define CSV_READER_H

#define _POSIX_C_SOURCE 200809L // Обязательно до #include <stdio.h> при строгом стандарте (-std=c11)
#include <stdio.h>

// Определяем сигнатуру функции-хандлера:
// - row_index: номер текущей строки (начиная с 0)
// - buf: указатель на прочитанную строку
// Возвращает true для продолжения чтения, false — для досрочной остановки.
typedef bool (*csv_row_handler_t)(size_t row_index, const char *buf);

static void trim_newline(char *str, ssize_t len);

void read_line(FILE *file, csv_row_handler_t on_row);

#endif // CSV_READER_H