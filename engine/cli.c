#include "analytics.h"
#include "parser.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static char input[8*1024*1024+1];
static Transaction rows[10000];

static void json_string(const char *s) {
    putchar('"');
    for (; *s; ++s) {
        unsigned char c = *s;
        if (c < 32) printf("\\u%04x", (unsigned)c);
        else {
            if (c == '"' || c == '\\') putchar('\\');
            putchar(c);
        }
    }
    putchar('"');
}

static void optional_string(const char *s) {
    if (*s) json_string(s);
    else fputs("null",stdout);
}

static void print_flow(const CashFlow *flow) {
    printf(",\"count\":%zu,\"credits\":\"%lld\",\"debits\":\"%lld\",\"net\":\"%lld\"}",
           flow->count, (long long)flow->credits, (long long)flow->debits,
           (long long)(flow->credits - flow->debits));
}

static void print_index(size_t index) {
    if (index == SIZE_MAX) fputs("null", stdout);
    else printf("%zu", index);
}

static void print_analytics(const Analytics *a, int year) {
    printf("],\"analytics\":{\"net\":\"%lld\",\"average\":\"%lld\","
           "\"average_debit\":\"%lld\",\"average_credit\":\"%lld\","
           "\"largest_debit_index\":", (long long)a->net, (long long)a->average,
           (long long)a->average_debit, (long long)a->average_credit);
    print_index(a->largest_debit);
    fputs(",\"largest_credit_index\":", stdout);
    print_index(a->largest_credit);
    fputs(",\"daily\":[", stdout);
    int comma = 0;
    for (int m = 0; m < 12; ++m) {
        for (int d = 0; d < 31; ++d) {
            const CashFlow *flow = &a->days[m][d];
            if (!flow->count) continue;
            printf("%s{\"date\":\"%04d-%02d-%02d\"", comma ? "," : "", year, m+1, d+1);
            print_flow(flow);
            comma = 1;
        }
    }
    fputs("],\"categories\":[", stdout);
    for (size_t i = 0; i < a->category_count; ++i) {
        printf("%s{\"category\":", i ? "," : "");
        json_string(a->categories[i].name);
        print_flow(&a->categories[i].flow);
    }
    puts("]}}");
}

#ifdef __EMSCRIPTEN__
// JavaScript writes UTF-8 directly into this reusable input buffer.
char *bca_input(void) { return input; }
size_t bca_limit(void) { return sizeof input - 1; }
#endif

int bca_run(size_t n, int year) {
    if (n >= sizeof input || memchr(input,0,n)) {
        fputs("Binary or oversized input\n",stderr);
        return 2;
    }
    input[n] = 0;
    Statement st;
    const char *error = bca_parse(input,year,rows,sizeof rows / sizeof *rows,&st);
    Analytics analytics;
    if (!error) error = bca_analyze(&st, &analytics);
    if (error) {
        fprintf(stderr,"Line %zu: %s\n",st.line,error);
        return 1;
    }
    fputs("{\"account\":{\"number\":",stdout);
    optional_string(st.account_number);
    fputs(",\"holder\":",stdout);
    optional_string(st.account_holder);
    fputs(",\"type\":",stdout);
    optional_string(st.account_type);
    fputs(",\"branch\":",stdout);
    optional_string(st.branch);
    fputs("},\"period\":",stdout);
    optional_string(st.period);
    printf(",\"currency\":\"IDR\",\"currency_assumed\":%s,\"scale\":2,\"opening\":\"%lld\","
           "\"closing\":\"%lld\",\"credits\":\"%lld\",\"debits\":\"%lld\","
           "\"count\":%zu,\"transactions\":[",
           *st.currency ? "false" : "true", (long long)st.opening,(long long)st.closing,(long long)st.credits,
           (long long)st.debits,st.count);
    for (size_t i=0; i<st.count; ++i) {
        Transaction *t = &rows[i];
        printf("%s{\"date\":\"%04d-%02d-%02d\",\"type\":\"%s\","
               "\"amount\":\"%lld\",\"balance\":\"%lld\",\"description\":",
               i ? "," : "",st.year,t->month,t->day,t->debit ? "debit" : "credit",
               (long long)t->amount,(long long)t->balance);
        json_string(t->description);
        fputs(",\"category\":",stdout);
        json_string(t->category);
        putchar('}');
    }
    print_analytics(&analytics, st.year);
    return 0;
}

#ifndef __EMSCRIPTEN__
int main(int argc, char **argv) {
    if (argc > 2 || (argc == 2 && (strlen(argv[1]) != 4 || argv[1][0] == '0' ||
                                  strspn(argv[1],"0123456789") != 4))) {
        fputs("Usage: bca [YEAR] < statement.txt\n",stderr);
        return 2;
    }
    int year = argc == 2 ? atoi(argv[1]) : 0;
    size_t n = fread(input,1,sizeof input,stdin);
    if (ferror(stdin)) {
        fputs("Unreadable input\n",stderr);
        return 2;
    }
    return bca_run(n, year);
}
#endif
