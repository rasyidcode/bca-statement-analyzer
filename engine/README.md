# BCA statement engine

From the engine directory, use GNU Make and GCC to build. The C tests use POSIX process APIs to check the CLI on Linux.

```sh
make
make test
./bca 2018 < tests/sample.txt
```

The CLI reads UTF-8 text from stdin. For a local text-based PDF, try
`pdftotext -layout statement.pdf - | ./bca`.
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
PDF extraction is separate from the engine.

## Statement headers

The CLI includes an account object with number, holder, type and branch.
Numbers stay strings to preserve leading zeros. The holder is taken from
the left column on the NO. REKENING row. Check this field for layouts where
the name appears elsewhere. JSON now contains personal data, so keep it private.

The CLI detects the year from a monthly header such as `PERIODE : APRIL 2018`
using full Indonesian month names (case insensitive). For headerless input,
supply the year as in the sample above. A supplied year must match the header.
Malformed periods, conflicting headers and dates outside the month are rejected.
The C API accepts year 0 for automatic detection. JSON retains the printed period.
Missing fields are null. Missing currency defaults to IDR with currency_assumed
set to true. Explicit non-IDR headers and conflicting repeated fields fail.

## Transaction categories

Each JSON transaction has a category alongside its debit or credit type.
The C API returns a static string. Rules in category.c match leading words
after joining continuation lines, ignoring ASCII case and extra spaces or tabs.
They describe bank operations, not spending purposes. For example, an incoming
transfer is not necessarily income. An amount alone never identifies a fee.

- Cash and deposits: atm_withdrawal, cash_deposit, deposit
- Transfers and charges: transfer, transfer_fee, admin_fee
- Payments: payment, card_payment, qr_payment
- Interest: interest, interest_tax

Unrecognized descriptions and direction mismatches on one-way rules return
uncategorized. They still contribute to balances and totals.

## Financial analytics

Call bca_analyze after a successful parse. The CLI includes its results in
analytics, using the same monetary scale as transactions.

- net is credits minus debits. Transfers count as cash flow.
- average uses absolute transaction amounts. average_credit and average_debit
  use only their respective rows. All means round half up to the nearest
  hundredth of a rupiah and return zero for an empty group.
- largest_debit_index and largest_credit_index reference the zero-based
  transactions array. Ties use the first row. Missing directions return null.
- daily lists active dates in chronological order. categories lists labels
  in first-seen order, including uncategorized. Both include count, credits,
  debits and net. The C result reserves space for 32 distinct categories.

## WebAssembly

With Emscripten and Node on PATH, run from the engine directory:

```sh
make wasm
make test-wasm
```

Serve wasm/index.mjs, wasm/module.mjs and wasm/module.wasm together over HTTP.
Use application/wasm for the binary. The two module files are generated and
ignored by Git. TypeScript declarations live in wasm/index.d.mts.

```js
import { createAnalyzer } from './wasm/index.mjs';

const analyze = await createAnalyzer();
const statement = analyze(statementText); // Supply extracted text, not PDF bytes.
const net = BigInt(statement.analytics.net);
```

Reuse the initialized function. Pass a numeric year as the second argument
for headerless text. Calls are synchronous and throw on errors. For large
inputs, initialize and call the module inside a dedicated Web Worker.
The wrapper clears the input buffer after each call. Parsed data may remain
in module memory, so terminate the worker when the user clears a session.
