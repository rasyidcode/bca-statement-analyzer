#ifndef BCA_PARSER_H
#define BCA_PARSER_H
#include <stdint.h>
#include <stddef.h>

typedef struct {
    int day, month, debit;
    int64_t amount, balance;
    const char *category; // Static label, never freed by the caller.
    char description[1024];
} Transaction;

typedef struct {
    // Optional header fields. Empty strings mean unavailable.
    char account_number[33], account_holder[128], account_type[80];
    char branch[128], period[64], currency[4];
    int year, period_month; // Month is zero if the header is absent.
    int64_t opening, closing, credits, debits;
    size_t count, debit_count, line;
    Transaction *rows;
} Statement;

// Classify a NUL-terminated description without changing it.
const char *bca_category(const char *description, int debit);

// Consumes mutable NUL-terminated text. Caller owns rows and text.
// Pass year 0 to require automatic detection from PERIODE.
// Returns NULL on success. Discard partial results on error.
const char *bca_parse(char *text, int year, Transaction *rows, size_t capacity,
                      Statement *out);
#endif
