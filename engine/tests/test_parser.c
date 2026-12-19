#define _POSIX_C_SOURCE 200809L
#include "../analytics.h"
#include "../parser.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

enum { LIMIT = 8192 };
static char sample[LIMIT], expected[LIMIT];

static void read_text(FILE *file, char *dest) {
    assert(file);
    size_t n = fread(dest, 1, LIMIT, file);
    assert(n < LIMIT && !ferror(file));
    dest[n] = 0;
    fclose(file);
}

static void fixture(char *dest, const char *header, const char *from, const char *to) {
    const char *pos = strstr(sample, from);
    assert(pos);
    int n = snprintf(dest, LIMIT, "%s%.*s%s%s", header, (int)(pos-sample),
                     sample, to, pos+strlen(from));
    assert(n >= 0 && n < LIMIT);
}

// Run the actual CLI with separate streams for diagnostics and JSON.
static void run_cli(const char *input, int status, const char *json, const char *year) {
    FILE *in = tmpfile(), *out = tmpfile(), *err = tmpfile();
    assert(in && out && err);
    if (fputs(input, in) == EOF || fflush(in)) abort();
    rewind(in);
    pid_t pid = fork();
    assert(pid >= 0);
    if (!pid) {
        if (dup2(fileno(in), 0) < 0 || dup2(fileno(out), 1) < 0 ||
            dup2(fileno(err), 2) < 0) _exit(126);
        execl("./bca", "bca", year, (char *)NULL);
        _exit(127);
    }
    int result;
    pid_t finished = waitpid(pid, &result, 0);
    assert(finished == pid && WIFEXITED(result) && WEXITSTATUS(result) == status);
    fclose(in);
    rewind(out);
    rewind(err);
    char actual[LIMIT], diagnostic[LIMIT];
    read_text(out, actual);
    read_text(err, diagnostic);
    assert(strcmp(actual, json) == 0);
    if (status) assert(strncmp(diagnostic, "Line ", 5) == 0);
    else assert(!diagnostic[0]);
}

static void check_cli(const char *input, int status, const char *json) {
    run_cli(input, status, json, "2018");
}

static void test_statement(void) {
    char input[LIMIT];
    strcpy(input, sample);
    Statement st;
    Transaction rows[3];
    const char *error = bca_parse(input, 2018, rows, 3, &st);
    assert(!error && st.count == 3 && st.debit_count == 2);
    assert(st.opening == 100000 && st.closing == 138950);
    assert(st.debits == 11050 && st.credits == 50000);
    assert(rows[0].balance == 89950 && rows[0].debit);
    assert(!rows[1].debit && rows[1].amount == 50000);
    assert(!strcmp(rows[1].description, "SETORAN 0123 REFERENCE \"A\""));
    check_cli(sample, 0, expected);

    fixture(input, "", "REFERENCE", "0304/FTSCY/TEST\n500.00\nREFERENCE");
    assert(!bca_parse(input, 2018, rows, 3, &st));
    assert(st.count == 3 && st.closing == 138950 && st.credits == 50000);
    assert(strstr(rows[1].description, "0304/FTSCY/TEST 500.00 REFERENCE"));

    fixture(input, "", "REFERENCE", "TANGGAL : 02/04 500.00\nREFERENCE");
    assert(!bca_parse(input, 2018, rows, 3, &st));
    assert(st.count == 3 && st.closing == 138950 && st.credits == 50000);
    assert(strstr(rows[1].description, "TANGGAL : 02/04 500.00 REFERENCE"));

    size_t n = 0;
    for (const char *p = sample; *p; ++p) {
        assert(n+2 < LIMIT);
        if (*p == '\n') input[n++] = '\r';
        input[n++] = *p == '.' ? ',' : *p == ',' ? '.' : *p;
    }
    input[n] = 0;
    check_cli(input, 0, expected);
}

static void test_headers(void) {
    const char *header =
        "REKENING TAHAPAN X\nKCP CONTOH\n"
        "NAMA   \"UJI\"        NO.   REKENING   :  0012345678\n"
        "ALAMAT CONTOH       HALAMAN : 1/2\n"
        "KOTA                PERIODE : APRIL  2018\n"
        "INDONESIA           MATA UANG : IDR\n";
    char input[LIMIT], json[LIMIT];
    const char *tail = strstr(expected, ",\"scale\"");
    assert(tail);
    fixture(input, header, "REKENING\n", header);
    int n = snprintf(json, LIMIT,
        "{\"account\":{\"number\":\"0012345678\",\"holder\":\"NAMA \\\"UJI\\\"\","
        "\"type\":\"TAHAPAN X\",\"branch\":\"KCP CONTOH\"},\"period\":\"APRIL 2018\","
        "\"currency\":\"IDR\",\"currency_assumed\":false%s", tail);
    assert(n > 0 && n < LIMIT);
    check_cli(input, 0, json);
    run_cli(input, 0, json, NULL);
    run_cli(input, 1, "", "2019");
    fixture(input, "NO REKENING: 0012345678\n", "", "");
    tail = strstr(expected, ",\"holder\"");
    assert(tail);
    n = snprintf(json, LIMIT, "{\"account\":{\"number\":\"0012345678\"%s", tail);
    assert(n > 0 && n < LIMIT);
    check_cli(input, 0, json);
}

static void test_period(void) {
    char input[LIMIT];
    Transaction rows[3];
    Statement st;
    run_cli(sample, 1, "", NULL);
    fixture(input, "", "REKENING", "PERIODE : MEI 2018");
    check_cli(input, 1, "");
    const char *bad[] = {
        "PERIODE : APRIL 20X8\n", "PERIODE : APRIL 0000\n",
        "PERIODE : UNKNOWN 2018\n", "PERIODE : MEI 2018\n",
        "PERIODE : APRIL 2018 extra\n"
    };
    for (size_t i = 0; i < sizeof bad / sizeof bad[0]; ++i) {
        fixture(input, bad[i], "", "");
        run_cli(input, 1, "", NULL);
    }
    fixture(input, "PERIODE : APRIL 2018\n", "REKENING", "PERIODE : MEI 2018");
    run_cli(input, 1, "", NULL);
    fixture(input, "PERIODE : APRIL 2018\n", "02/04", "02/05");
    run_cli(input, 1, "", NULL);

    for (int year = 2023; year <= 2024; ++year) {
        char header[64];
        snprintf(header, sizeof header, "PERIODE : Februari %d\n", year);
        fixture(input, header, "04/04", "29/04");
        for (char *p = input; (p = strstr(p, "/04")); p += 3) p[2] = '2';
        const char *error = bca_parse(input, 0, rows, 3, &st);
        assert(st.year == year && st.period_month == 2);
        if (year == 2023) assert(error && !strcmp(error, "invalid date"));
        else assert(!error && rows[2].day == 29);
    }
}

static void test_rejections(void) {
    char oversized[1025], input[LIMIT];
    memset(oversized, 'R', 1024);
    oversized[1024] = 0;
    const char *cases[][2] = {
        {"REKENING", "MATA UANG : USD"},
        {"REKENING", "NO. REKENING : 1X"},
        {"REKENING", "NO. REKENING : 123456789012345678901234567890123"},
        {"REKENING", "NO. REKENING : 222"},
        {"02/04", "31/04"}, {"100.50", "10,0.50"},
        {"100.50", "999999999999999999999999999999.00"},
        {"1,399.50", "1,399.51"}, {"110.50 2", "110.50 1"},
        {"500.00 1\n", "501.00 1\n"}, {"SALDO AKHIR : 1,389.50", ""},
        {"REFERENCE", "5/04 BAD ROW"}, {"REFERENCE", "0304/04 BAD ROW"},
        {"REFERENCE", "501.00\nREFERENCE"}, {"REFERENCE", "DB\nREFERENCE"},
        {"REFERENCE", "TANGGAL : 02/04 501.00\nREFERENCE"},
        {"REFERENCE", "TANGGAL : 02/04 EXTRA 500.00\nREFERENCE"},
        {"REFERENCE", oversized}, {"REFERENCE", "05/04 BAD ROW"}
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        fixture(input, "NO. REKENING : 111\n", cases[i][0], cases[i][1]);
        check_cli(input, 1, "");
    }
}

static void test_categories(void);
static void test_analytics(void);
int main(void) {
    read_text(fopen("tests/sample.txt", "r"), sample);
    read_text(fopen("tests/expected.json", "r"), expected);
    test_statement();
    test_categories();
    test_analytics();
    test_headers();
    test_period();
    test_rejections();
    puts("Parser and CLI tests passed");
    return 0;
}

static void test_categories(void) {
    static const struct {
        const char *description;
        int debit;
        const char *expected;
    } cases[] = {
        {"  tarikan  atm 123", 1, "atm_withdrawal"},
        {"SETORAN TUNAI 001", 0, "cash_deposit"},
        {"SETORAN 123", 0, "deposit"},
        {"BIAYA ADM", 1, "admin_fee"},
        {"BIAYA TRANSFER", 1, "transfer_fee"},
        {"SWITCHING DB     TRANSFER KE 001", 1, "transfer"},
        {"SWITCHING DB BIAYA TRANSFER", 1, "transfer_fee"},
        {"TRSF E-BANKING CR", 0, "transfer"},
        {"TRSF E-BANKING DB", 1, "transfer"},
        {"BUNGA", 0, "interest"},
        {"PAJAK BUNGA", 1, "interest_tax"},
        {"KARTU DEBIT", 1, "card_payment"},
        {"DEBIT\tQR", 1, "qr_payment"},
        {"QRIS: TOKO", 1, "qr_payment"},
        {"PEMBAYARAN", 1, "payment"},
        {"BIAYA ADM", 0, "uncategorized"},
        {"SWITCHING DB", 1, "uncategorized"},
        {"TRANSFERABLE", 0, "uncategorized"},
        {"CATATAN TARIKAN ATM", 1, "uncategorized"},
        {"", 0, "uncategorized"}
    };
    for (size_t i = 0; i < sizeof cases / sizeof cases[0]; ++i) {
        const char *label = bca_category(cases[i].description, cases[i].debit);
        assert(!strcmp(label, cases[i].expected));
    }

    char input[LIMIT];
    fixture(input, "", "TARIKAN ATM 100.50 DB", "SWITCHING DB 100.50 DB\n TRANSFER KE 001");
    Statement st;
    Transaction rows[3];
    const char *error = bca_parse(input, 2018, rows, 3, &st);
    assert(!error && !strcmp(rows[0].category, "transfer"));
    assert(!strcmp(rows[0].description, "SWITCHING DB TRANSFER KE 001"));
    fixture(input, "", "BIAYA ADM", "UNKNOWN");
    error = bca_parse(input, 2018, rows, 3, &st);
    assert(!error && !strcmp(rows[2].category, "uncategorized"));
    assert(st.closing == 138950 && st.debits == 11050);
}

static void test_analytics(void) {
    Analytics a;
    Statement st = {0};
    assert(!bca_analyze(&st, &a));
    assert(!a.category_count && !a.average && a.largest_credit == SIZE_MAX);
    assert(a.largest_debit == SIZE_MAX);

    char input[] =
        "01/04 SALDO AWAL 10.00\n"
        "01/04 TRSF 1.01 DB\n"
        "01/04 TRSF 0.50\n"
        "02/04 TRSF 1.01 DB\n"
        "02/04 UNKNOWN 0.51\n"
        "SALDO AWAL : 10.00\nMUTASI CR : 1.01 2\n"
        "MUTASI DB : 2.02 2\nSALDO AKHIR : 8.99\n";
    Transaction rows[4];
    assert(!bca_parse(input, 2018, rows, 4, &st));
    assert(!bca_analyze(&st, &a));
    assert(a.net == -101 && a.net == st.closing - st.opening);
    assert(a.average == 76 && a.average_debit == 101 && a.average_credit == 51);
    assert(a.largest_debit == 0 && a.largest_credit == 3);
    assert(a.category_count == 2 && !strcmp(a.categories[1].name, "uncategorized"));
    assert(a.categories[0].flow.count == 3 && a.categories[0].flow.credits == 50);
    assert(a.days[3][0].count == 2 && a.days[3][1].credits == 51);
    for (int by_day = 0; by_day <= 1; ++by_day) {
        CashFlow sum = {0};
        size_t n = by_day ? 12*31 : a.category_count;
        for (size_t i = 0; i < n; ++i) {
            CashFlow f = by_day ? a.days[i/31][i%31] : a.categories[i].flow;
            sum.count += f.count;
            sum.credits += f.credits;
            sum.debits += f.debits;
        }
        assert(sum.count == st.count && sum.credits == st.credits && sum.debits == st.debits);
    }

    rows[0].amount = rows[1].amount = INT64_MAX;
    st = (Statement){.rows=rows, .count=1, .debit_count=1, .debits=INT64_MAX};
    assert(!bca_analyze(&st, &a));
    assert(a.average_credit == 0 && a.largest_credit == SIZE_MAX);
    st.count = 2;
    st.credits = INT64_MAX;
    assert(!bca_analyze(&st, &a));
    assert(a.average == INT64_MAX && a.net == 0);
}
