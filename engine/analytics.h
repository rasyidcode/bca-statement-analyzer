#ifndef BCA_ANALYTICS_H
#define BCA_ANALYTICS_H
#include "parser.h"

typedef struct {
    size_t count;
    int64_t credits, debits;
} CashFlow;

typedef struct {
    const char *name;
    CashFlow flow;
} CategoryFlow;

typedef struct {
    int64_t net, average, average_debit, average_credit;
    size_t largest_debit, largest_credit; // Zero-based row or SIZE_MAX.
    CashFlow days[12][31]; // Zero-based month, day.
    CategoryFlow categories[32];
    size_t category_count;
} Analytics;

// Requires a successfully parsed statement. Returns NULL on success.
const char *bca_analyze(const Statement *st, Analytics *out);
#endif
