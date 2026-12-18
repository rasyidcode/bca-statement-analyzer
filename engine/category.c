#include "parser.h"

// Match complete leading words. A merchant or a memo later in the
// description must not change the transaction's category.
static int starts_with_words(const char *text, const char *prefix) {
    while (*prefix) {
        if (*prefix == ' ') {
            if (*text != ' ' && *text != '\t') return 0;
            while (*text == ' ' || *text == '\t') ++text;
        } else {
            char c = *text++;
            if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
            if (c != *prefix) return 0;
        }
        ++prefix;
    }
    return !*text || *text == ' ' || *text == '\t' || *text == ':';
}

const char *bca_category(const char *description, int debit) {
    enum { CREDIT, DEBIT, BOTH };
    // Specific rules precede general ones. SWITCHING alone is ambiguous.
    static const struct {
        const char *prefix;
        int direction;
        const char *category;
    } rules[] = {
        {"TARIKAN ATM", DEBIT, "atm_withdrawal"},
        {"TARIK TUNAI ATM", DEBIT, "atm_withdrawal"},
        {"SETORAN TUNAI", CREDIT, "cash_deposit"},
        {"SETORAN", CREDIT, "deposit"},
        {"BIAYA ADM", DEBIT, "admin_fee"},
        {"BIAYA ADMINISTRASI", DEBIT, "admin_fee"},
        {"BIAYA TRANSFER", DEBIT, "transfer_fee"},
        {"BIAYA TRSF", DEBIT, "transfer_fee"},
        {"SWITCHING DB BIAYA TRANSFER", DEBIT, "transfer_fee"},
        {"SWITCHING DB TRANSFER", DEBIT, "transfer"},
        {"SWITCHING DB TRF", DEBIT, "transfer"},
        {"SWITCHING CR TRANSFER", CREDIT, "transfer"},
        {"TRSF", BOTH, "transfer"},
        {"TRANSFER", BOTH, "transfer"},
        {"PAJAK BUNGA", DEBIT, "interest_tax"},
        {"BUNGA", CREDIT, "interest"},
        {"KARTU DEBIT", DEBIT, "card_payment"},
        {"DEBIT QR", DEBIT, "qr_payment"},
        {"QRIS", DEBIT, "qr_payment"},
        {"PEMBAYARAN", DEBIT, "payment"}
    };
    while (*description == ' ' || *description == '\t') ++description;
    for (size_t i = 0; i < sizeof rules / sizeof rules[0]; ++i) {
        if (starts_with_words(description, rules[i].prefix)) {
            if (rules[i].direction != BOTH && rules[i].direction != !!debit)
                return "uncategorized";
            return rules[i].category;
        }
    }
    return "uncategorized";
}
