#include "analytics.h"
#include <string.h>

// Round half up without adding a rounding offset to a near-limit sum.
static int64_t mean(uint64_t sum, size_t count) {
    if (!count) return 0;
    return (int64_t)(sum / count + (sum % count >= count/2 + count%2));
}

static void add(CashFlow *flow, const Transaction *row) {
    flow->count++;
    if (row->debit) flow->debits += row->amount;
    else flow->credits += row->amount;
}

const char *bca_analyze(const Statement *st, Analytics *out) {
    *out = (Analytics){.largest_debit = SIZE_MAX, .largest_credit = SIZE_MAX};
    out->net = st->credits - st->debits;
    // Both validated direction totals fit int64_t, their sum fits uint64_t.
    out->average = mean((uint64_t)st->credits + st->debits, st->count);
    out->average_debit = mean(st->debits, st->debit_count);
    out->average_credit = mean(st->credits, st->count - st->debit_count);

    for (size_t i = 0; i < st->count; ++i) {
        const Transaction *row = &st->rows[i];
        size_t *largest = row->debit ? &out->largest_debit : &out->largest_credit;
        if (*largest == SIZE_MAX || row->amount > st->rows[*largest].amount)
            *largest = i;
        add(&out->days[row->month-1][row->day-1], row);

        size_t j = 0;
        while (j < out->category_count && strcmp(out->categories[j].name, row->category))
            ++j;
        if (j == out->category_count) {
            if (j == sizeof out->categories / sizeof out->categories[0])
                return "too many categories";
            out->categories[j].name = row->category;
            out->category_count++;
        }
        add(&out->categories[j].flow, row);
    }
    return NULL;
}
