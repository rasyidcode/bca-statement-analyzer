// Independent check of the PDF generator with Poppler and the native CLI.
import assert from 'node:assert/strict';
import { readFileSync } from 'node:fs';
import { syntheticPdf } from './browser/fixture.mjs';

if (process.argv[2] === '--generate') {
    process.stdout.write(syntheticPdf());
} else {
    const expected = JSON.parse(readFileSync(new URL('expected.json', import.meta.url)));
    expected.account.number = '0012345678';
    expected.account.holder = 'CONTOH';
    expected.period = 'APRIL 2018';
    assert.deepEqual(JSON.parse(readFileSync(0, 'utf8')), expected);
    console.log('Synthetic PDF matches native reference');
}
