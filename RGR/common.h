#ifndef COMMON_H
#define COMMON_H

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

#include <openssl/rand.h>

enum { MAX_VERTICES = 1000, COLOR_COUNT = 3 };

typedef struct {
    int u;
    int v;
} Edge;

static inline int parse_int(const char *text, int min, int max, int *result)
{
    char *end;
    errno = 0;
    long value = strtol(text, &end, 10);
    if (errno == ERANGE || end == text || *end != '\0' || value < min || value > max) {
        return 0;
    }
    *result = (int)value;
    return 1;
}

static inline void random_bytes(void *buffer, int size)
{
    if (RAND_bytes(buffer, size) != 1) {
        fprintf(stderr, "Ошибка генератора случайных чисел.\n");
        exit(2);
    }
}

/* Отбрасываем остаток диапазона, чтобы все индексы были равновероятны. */
static inline int random_index(int count)
{
    uint32_t value;
    uint32_t limit = UINT32_MAX - UINT32_MAX % (uint32_t)count;
    do {
        random_bytes(&value, sizeof value);
    } while (value >= limit);
    return (int)(value % (uint32_t)count);
}

#endif
