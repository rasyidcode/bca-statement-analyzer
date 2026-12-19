import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { createAnalyzer } from '../wasm/index.mjs';

const analyze = await createAnalyzer();
const sample = readFileSync('tests/sample.txt', 'utf8');
const header = 'NAMA ÉKA NO. REKENING : 0012345678\nPERIODE : APRIL 2024\n';
const native = JSON.parse(readFileSync(0, "utf8"));
assert.deepEqual(analyze(sample, 2018), native);

assert.deepEqual(analyze(sample, 2018), native);
const continued = analyze(sample.replace('REFERENCE', '0304/FTSCY/TEST\n500.00\nREFERENCE'), 2018);
const expected = structuredClone(native);
expected.transactions[1].description = 'SETORAN 0123 0304/FTSCY/TEST 500.00 REFERENCE "A"';
assert.deepEqual(continued, expected);
assert.throws(() => analyze(sample.replace('REFERENCE', '501.00\nREFERENCE'), 2018),
    /Line 5: ambiguous continuation amount/);
const dated = analyze(sample.replace('REFERENCE', 'TANGGAL : 02/04 500.00\nREFERENCE'), 2018);
expected.transactions[1].description = 'SETORAN 0123 TANGGAL : 02/04 500.00 REFERENCE "A"';
assert.deepEqual(dated, expected);
assert.throws(() => analyze(sample.replace('REFERENCE', 'TANGGAL : 02/04 501.00\nREFERENCE'), 2018),
    /ambiguous continuation amount/);
const unicode = analyze(header + sample.replace("REFERENCE", "Kafé ☕"));
assert.equal(unicode.account.holder, "NAMA ÉKA");
assert.match(unicode.transactions[1].description, /Kafé ☕/);
assert.throws(() => analyze(sample), /missing PERIODE/);
assert.throws(() => analyze(header + sample, 2018), /conflicts/);
assert.throws(() => analyze(sample, '2018'), RangeError);
assert.throws(() => analyze(null), TypeError);
assert.throws(() => analyze('é'.repeat(4194305)), RangeError);
assert.throws(() => analyze(header + sample + '\0'), /Binary/);
assert.throws(() => analyze(header + sample.replace('100.50', '100.51')), /mismatch/);
assert.equal(analyze(header + sample).transactions[0].date, "2024-04-02");
assert.deepEqual(analyze(sample, 2018), native);

// Exercise output longer than a stdio buffer and a 64-bit amount beyond JS safe integers.
assert.match(analyze(header + sample.replace("REFERENCE", "é".repeat(470))).transactions[1].description, /é{470}/);
const large = analyze(header + '01/04 SALDO AWAL 0.00\n02/04 SETORAN 90071992547409.93\n' +
    'SALDO AWAL : 0.00\nMUTASI CR : 90071992547409.93 1\nMUTASI DB : 0.00 0\n' +
    'SALDO AKHIR : 90071992547409.93\n');
assert.equal(large.analytics.net, "9007199254740993");
console.log('WebAssembly and native CLI parity tests passed');
