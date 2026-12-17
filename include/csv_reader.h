#ifndef CSV_READER_H
#define CSV_READER_H

#define _POSIX_C_SOURCE 200809L // Обязательно до #include <stdio.h> при строгом стандарте (-std=c11)
#include <stdio.h>

static void trim_newline(char *str, ssize_t len);

void read_line(FILE *file);

static void csv_parse(const char *buf);

#endif // CSV_READER_H