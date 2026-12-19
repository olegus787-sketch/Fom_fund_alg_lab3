#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>

typedef enum {
    OK, INVALID, RANGE, IO
} Status;

static uintmax_t bit_add(uintmax_t a, uintmax_t b)
{
    while (b) {
        uintmax_t carry = (a & b) << 1;
        a ^= b;
        b = carry;
    }
    return a;
}

static uintmax_t bit_sub(uintmax_t a, uintmax_t b)
{
    return bit_add(a, bit_add(~b, 1));
}

static Status decimal(const char *text, bool allow_sign,
                      bool *negative, uintmax_t *magnitude)
{
    if (!text || !negative || !magnitude) return INVALID;
    bool minus = text[0] == '-';
    size_t i = allow_sign && (minus || text[0] == '+');
    if (!text[i]) return INVALID;

    uintmax_t limit = minus ? bit_sub(0, (uintmax_t)INTMAX_MIN) : (uintmax_t)INTMAX_MAX;
    uintmax_t value = 0;
    while (text[i]) {
        if (text[i] < '0' || text[i] > '9') return INVALID;
        uintmax_t digit = bit_sub(text[i], '0');
        /* Десять копий числа получаем двумя сдвигами и сложением. */
        if (value > (limit >> 3)) return RANGE;
        uintmax_t eight = value << 3;
        uintmax_t twice = value << 1;
        if (twice > bit_sub(limit, eight)) return RANGE;
        value = bit_add(eight, twice);
        if (digit > bit_sub(limit, value)) return RANGE;
        value = bit_add(value, digit);
        i = bit_add(i, 1);
    }
    *negative = minus && value;
    *magnitude = value;
    return OK;
}

static Status convert(uintmax_t value, bool negative, uintmax_t r,
                      char *out, size_t capacity)
{
    if (!out || !capacity || r < 1 || r > 5) return INVALID;
    const char alphabet[] = "0123456789ABCDEFGHIJKLMNOPQRSTUV";
    uintmax_t mask = bit_sub((uintmax_t)1 << r, 1);
    size_t start = negative && value;
    size_t end = start;
    if (start) out[0] = '-';
    do {
        if (end >= bit_sub(capacity, 1)) return RANGE;
        out[end] = alphabet[value & mask];
        end = bit_add(end, 1);
        value >>= r;
    } while (value);
    out[end] = '\0';

    /* Переворачиваем только цифры, оставляя знак на месте. */
    while (start < end) {
        end = bit_sub(end, 1);
        char tmp = out[start];
        out[start] = out[end];
        out[end] = tmp;
        start = bit_add(start, 1);
    }
    return OK;
}

int main(int argc, char **argv)
{
    if (argc != 3 || !argv) {
        fputs("Usage: lab01 NUMBER R\n", stderr);
        return EXIT_FAILURE;
    }
    bool negative, unused_sign;
    uintmax_t magnitude, r;
    size_t capacity = 2;
    for (uintmax_t bits = UINTMAX_MAX; bits; bits >>= 1)
        capacity = bit_add(capacity, 1);
    char output[capacity];

    Status st = decimal(argv[1], true, &negative, &magnitude);
    if (st == OK) st = decimal(argv[2], false, &unused_sign, &r);
    if (st == OK) st = convert(magnitude, negative, r, output, capacity);
    if (st == OK && (puts(output) == EOF || fflush(stdout) == EOF)) st = IO;
    if (st == INVALID) fputs("invalid input\n", stderr);
    if (st == RANGE) fputs("value out of range\n", stderr);
    if (st == IO) fputs("I/O error\n", stderr);
    return st == OK ? EXIT_SUCCESS : EXIT_FAILURE;
}
