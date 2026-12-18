# BCA statement engine

From the engine directory, use GNU Make and GCC to build. Tests require Python 3.

```sh
make
make test
./bca 2018 < tests/sample.txt
```

The CLI takes the statement year and UTF-8 text on stdin. For a local text-based PDF, try
`pdftotext -layout statement.pdf - | ./bca 2018`. Check the year yourself.
Keep statements and output outside the repository.

The parser expects a dated SALDO AWAL, DD/MM rows in reading order, then
SALDO AWAL, MUTASI CR and DB with counts, and SALDO AKHIR.
An amount followed by DB is a debit. Unmarked amounts are credits.
Printed balances are optional on transaction rows. A missing one is calculated.
Descriptions may span lines. Branch codes can remain in the description.
The parser checks amounts and counts, but cannot verify description boundaries
or guarantee compatibility with other layouts. Only nonnegative printed amounts
with two decimal places are supported.

JSON money fields are integer strings in hundredths of a rupiah (scale 2).
For example, "10050" means Rp 100.50. Exit 1 indicates a parsing or validation
failure, 2 an input or usage error. The CLI accepts up to 8 MiB and 10,000 rows.
Descriptions are limited to 1023 bytes. See parser.h for the caller-owned C API.
PDF extraction, metadata detection, categories and WebAssembly bindings are separate work.

## Statement headers

The CLI includes an account object with number, holder, type and branch.
Numbers stay strings to preserve leading zeros. The holder is taken from
the left column on the NO. REKENING row. Check this field for layouts where
the name appears elsewhere. JSON now contains personal data, so keep it private.

The period is the printed PERIODE text. YEAR still determines transaction dates.
Missing fields are null. Missing currency defaults to IDR with currency_assumed
set to true. Explicit non-IDR headers and conflicting repeated fields fail.
