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

int main(int argc, char **argv) {
    if (argc != 2 || strlen(argv[1]) != 4 || strspn(argv[1],"0123456789") != 4) {
        fputs("Usage: bca YEAR < statement.txt\n",stderr);
        return 2;
    }
    int year = atoi(argv[1]);
    size_t n = fread(input,1,sizeof input,stdin);
    if (ferror(stdin) || n == sizeof input || memchr(input,0,n)) {
        fputs("Unreadable, binary or oversized input\n",stderr);
        return 2;
    }
    Statement st;
    const char *error = bca_parse(input,year,rows,sizeof rows / sizeof *rows,&st);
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
               i ? "," : "",year,t->month,t->day,t->debit ? "debit" : "credit",
               (long long)t->amount,(long long)t->balance);
        json_string(t->description);
        putchar('}');
    }
    puts("]}");
    return 0;
}
