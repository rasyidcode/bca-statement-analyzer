#include "parser.h"
#include <string.h>

static int digit(char c) { return c >= '0' && c <= '9'; }
static int space(char c) { return c == ' ' || c == '\t' || c == '\r' || c == '\f'; }

static char *trim(char *p) {
    while (space(*p)) ++p;
    char *end = p + strlen(p);
    while (end > p && space(end[-1])) *--end = 0;
    return p;
}

// Accept grouped or plain amounts with exactly two fractional digits.
static int money(const char *p, int64_t *result) {
    size_t len = strlen(p);
    if (len < 4) return 0;
    char point = p[len-3];
    if (point != '.' && point != ',') return 0;
    char group = point == '.' ? ',' : '.';
    int grouped = 0, width = 0;
    int64_t n = 0;
    for (size_t i = 0; i < len; ++i) {
        if (i == len-3) {
            if (!width || (grouped && width != 3)) return 0;
            continue;
        }
        if (i < len-3 && p[i] == group) {
            if (!width || width > 3 || (grouped && width != 3)) return 0;
            grouped = 1;
            width = 0;
            continue;
        }
        if (!digit(p[i])) return 0;
        int d = p[i]-'0';
        if (n > (INT64_MAX-d)/10) return 0;
        n = n*10+d;
        ++width;
    }
    *result = n;
    return 1;
}

static char *last(char *s) {
    char *p = s + strlen(s);
    while (p > s && !space(p[-1])) --p;
    return p;
}

static void remove_last(char *s) {
    *last(s) = 0;
    trim(s);
}

static int append(Transaction *t, const char *s) {
    size_t n = strlen(t->description);
    if (!*s || n + (n != 0) + strlen(s) >= sizeof t->description) return 0;
    if (n) t->description[n++] = ' ';
    strcpy(t->description+n, s);
    return 1;
}

// A transfer reference can start with four digits followed by a slash
// and an operation code. Keep rejecting malformed DD/MM rows.
static int transfer_reference(const char *s) {
    for (int i = 0; i < 4; ++i)
        if (!digit(s[i])) return 0;
    if (s[4] != '/') return 0;
    const char *code = s + 5;
    const char *end = code;
    while (*end >= 'A' && *end <= 'Z') ++end;
    return end > code && *end == '/' && end[1] && !space(end[1]);
}

// A transfer may repeat its nominal amount after "TANGGAL : DD/MM".
// This is a reference date, not the posting date or statement period.
static int dated_amount(const char *s, const char *amount) {
    if (strncmp(s, "TANGGAL", 7)) return 0;
    s += 7;
    while (space(*s)) ++s;
    if (*s != ':') return 0;
    ++s;
    while (space(*s)) ++s;
    if (amount - s < 6 || !digit(s[0]) || !digit(s[1]) || s[2] != '/' ||
        !digit(s[3]) || !digit(s[4])) return 0;
    s += 5;
    while (space(*s)) ++s;
    return s == amount;
}

static int valid_date(int day, int month, int year) {
    static const int days[] = {0,31,28,31,30,31,30,31,31,30,31,30,31};
    int leap = year%4 == 0 && (year%100 != 0 || year%400 == 0);
    return month >= 1 && month <= 12 && day >= 1 &&
           day <= days[month] + (month == 2 && leap);
}

static int footer_value(char *value, int64_t expected, size_t count, int has_count) {
    if (has_count) {
        char *p = last(value);
        size_t n = 0;
        if (!*p) return 0;
        for (; *p; ++p) {
            if (!digit(*p) || n > (SIZE_MAX-9)/10) return 0;
            n = n*10 + (*p-'0');
        }
        if (n != count) return 0;
        remove_last(value);
    }
    int64_t amount;
    return money(value, &amount) && amount == expected;
}

// Repeated headers must describe the same account on every page.
static int set_field(char *dest, size_t capacity, const char *value) {
    if (!*value || strlen(value) >= capacity || (*dest && strcmp(dest,value)))
        return 0;
    strcpy(dest,value);
    return 1;
}

static const char *read_period(const char *value, Statement *out) {
    static const char *months[] = {
        "JANUARI", "FEBRUARI", "MARET", "APRIL", "MEI", "JUNI",
        "JULI", "AGUSTUS", "SEPTEMBER", "OKTOBER", "NOVEMBER", "DESEMBER"
    };
    const char *p = strchr(value, ' ');
    if (!p || strlen(p+1) != 4) return "expected PERIODE month and year";
    size_t len = (size_t)(p-value);
    int month = 0;
    for (int i = 0; i < 12; ++i) {
        if (strlen(months[i]) != len) continue;
        size_t j = 0;
        for (; j < len; ++j) {
            char c = value[j];
            if (c >= 'a' && c <= 'z') c -= 'a'-'A';
            if (c != months[i][j]) break;
        }
        if (j == len) { month = i+1; break; }
    }
    if (!month) return "unknown PERIODE month";
    int year = 0;
    for (++p; *p; ++p) {
        if (!digit(*p)) return "invalid PERIODE year";
        year = year*10 + (*p-'0');
    }
    if (year < 1000) return "invalid PERIODE year";
    if (out->year && year != out->year) return "year conflicts with PERIODE";
    if (out->period_month && month != out->period_month) return "conflicting PERIODE months";
    if (!*out->period) strcpy(out->period,value); // Known month plus four digits.
    out->year = year;
    out->period_month = month;
    return NULL;
}

static const char *read_header(char *s, Statement *out) {
    // Flatten PDF column spacing only in the header.
    char *write = s;
    for (char *p = s; *p; ++p) {
        if (!space(*p)) *write++ = *p;
        else if (write != s && write[-1] != ' ') *write++ = ' ';
    }
    *write = 0;

    char *label = strstr(s,"NO. REKENING");
    if (!label) label = strstr(s,"NO REKENING");
    if (label) {
        char *colon = strchr(label, ':');
        if (!colon) return "missing account number separator";
        char *number = trim(colon+1);
        if (strspn(number,"0123456789") != strlen(number) ||
            !set_field(out->account_number,sizeof out->account_number,number))
            return "invalid or conflicting account number";
        // In the two-column layout only the number row carries the name.
        *label = 0;
        char *name = trim(s);
        if (*name && !set_field(out->account_holder,sizeof out->account_holder,name))
            return "invalid or conflicting account holder";
    } else if ((label = strstr(s,"MATA UANG"))) {
        char *colon = strchr(label, ':');
        if (!colon || strcmp(trim(colon+1),"IDR")) return "expected IDR currency";
        strcpy(out->currency,"IDR");
    } else if ((label = strstr(s,"PERIODE"))) {
        char *colon = strchr(label, ':');
        if (!colon) return "missing PERIODE separator";
        return read_period(trim(colon+1),out);
    } else if (!strncmp(s,"REKENING ",9)) {
        if (!set_field(out->account_type,sizeof out->account_type,s+9))
            return "invalid or conflicting account type";
    } else if (!strncmp(s,"KCP ",4) || !strncmp(s,"KCU ",4)) {
        if (!set_field(out->branch,sizeof out->branch,s))
            return "invalid or conflicting branch";
    }
    return NULL;
}

const char *bca_parse(char *text, int year, Transaction *rows, size_t capacity,
                      Statement *out) {
    *out = (Statement){.rows = rows};
    if (year && (year < 1000 || year > 9999)) return "invalid year";
    out->year = year;
    int opening_month = 0;
    int started = 0, footer = 0, page_header = 0;
    while (text) {
        ++out->line;
        char *s = text;
        text = strchr(s, '\n');
        if (text) *text++ = 0;
        s = trim(s);
        if (!*s) continue;
        if (!strncmp(s,"TANGGAL",7) && strstr(s,"KETERANGAN")) {
            page_header = 0;
            continue;
        }
        if (!started || page_header) {
            int prior_month = out->period_month;
            const char *error = read_header(s,out);
            if (error) return error;
            if (started && !prior_month && out->period_month) {
                if (opening_month != out->period_month) return "opening date outside statement period";
                for (size_t i = 0; i < out->count; ++i)
                    if (rows[i].month != out->period_month) return "date outside statement period";
            }
        }
        if (page_header) continue;
        if (!strncmp(s,"Bersambung",10) || !strncmp(s,"BERSAMBUNG",10)) {
            page_header = 1;
            continue;
        }
        if (started && (!strncmp(s,"SALDO ",6) || !strncmp(s,"MUTASI ",7))) {
            char *v = strchr(s, ':');
            if (!v) return "missing summary separator";
            *v++ = 0;
            trim(s);
            v = trim(v);
            int flag;
            int64_t expected;
            size_t count = 0;
            if (!strcmp(s,"SALDO AWAL")) { flag = 1; expected = out->opening; }
            else if (!strcmp(s,"MUTASI CR")) {
                flag = 2; expected = out->credits; count = out->count-out->debit_count;
            } else if (!strcmp(s,"MUTASI DB")) {
                flag = 4; expected = out->debits; count = out->debit_count;
            } else if (!strcmp(s,"SALDO AKHIR")) { flag = 8; expected = out->closing; }
            else return "unknown summary";
            if ((footer & flag) || !footer_value(v,expected,count,flag == 2 || flag == 4))
                return "summary mismatch";
            footer |= flag;
            continue;
        }
        if (footer) return "unexpected text after summary";
        if (strlen(s)<6 || !digit(s[0]) || !digit(s[1]) || s[2]!='/' ||
            !digit(s[3]) || !digit(s[4]) || !space(s[5])) {
            if (!started) continue;
            if (!out->count) return "continuation before first transaction";
            Transaction *previous = &rows[out->count-1];
            char *tail = last(s);
            int64_t amount;
            if (money(tail, &amount)) {
                // An exact echo of the posted amount is description text.
                // Never infer a new posting or change the reconciled totals.
                if (amount != previous->amount || (tail != s && !dated_amount(s, tail)))
                    return "ambiguous continuation amount";
            }
            if (!strcmp(tail, "DB") || !strcmp(tail, "CR"))
                return "detached continuation marker";
            if (digit(*s) && strchr(s, '/') && !transfer_reference(s))
                return "ambiguous continuation date";
            if (!append(previous, s)) return "oversized continuation";
            continue;
        }
        int day = 10*(s[0]-'0') + s[1]-'0', month = 10*(s[3]-'0') + s[4]-'0';
        if (!out->year) return "missing PERIODE before opening balance; supply YEAR";
        if (!valid_date(day,month,out->year)) return "invalid date";
        if (out->period_month && month != out->period_month)
            return "date outside statement period";
        s = trim(s+5);
        if (!started) {
            if (!money(last(s),&out->opening)) return "invalid opening balance";
            remove_last(s);
            if (strcmp(s,"SALDO AWAL")) return "expected SALDO AWAL";
            out->closing = out->opening;
            opening_month = month;
            started = 1;
            continue;
        }
        if (out->count >= capacity) return "transaction capacity exceeded";
        Transaction *t = &rows[out->count];
        *t = (Transaction){.day=day,.month=month};
        // Read from the right to preserve numbers inside descriptions.
        int64_t printed = 0, previous;
        int has_balance = 0;
        if (money(last(s),&printed)) {
            remove_last(s);
            has_balance = !strcmp(last(s),"DB") || !strcmp(last(s),"CR") ||
                          money(last(s),&previous);
            if (!has_balance) t->amount = printed;
        }
        t->debit = !strcmp(last(s),"DB");
        if (t->debit || !strcmp(last(s),"CR") || has_balance) {
            if (t->debit || !strcmp(last(s),"CR")) remove_last(s);
            if (!money(last(s),&t->amount)) return "invalid amount";
            remove_last(s);
        }
        if (!t->amount || !append(t,s)) return "invalid transaction";
        int64_t *total = t->debit ? &out->debits : &out->credits;
        if (*total > INT64_MAX-t->amount ||
            (!t->debit && out->closing > INT64_MAX-t->amount))
            return "amount overflow";
        *total += t->amount;
        out->closing += t->debit ? -t->amount : t->amount;
        t->balance = out->closing;
        if (has_balance && printed != t->balance) return "running balance mismatch";
        ++out->count;
        out->debit_count += t->debit;
    }
    if (footer != 15) return "missing statement or incomplete summary";
    for (size_t i = 0; i < out->count; ++i)
        rows[i].category = bca_category(rows[i].description, rows[i].debit);
    return NULL;
}
