import { extractText } from "../pdf/extract.mjs";
import assert from 'node:assert/strict';
import { pageText } from '../pdf/layout.mjs';

function span(str, x, y) {
    return { str, transform: [10, 0, 0, 10, x, y], width: str.length * 5, dir: 'ltr' };
}

assert.equal(pageText([
    span('DB', 150, 99.5), span('REFERENCE', 40, 85), span('100', 100, 100),
    span('02/04', 0, 100), span('.50', 115, 100), span('ATM', 40, 101),
    span(' ', 80, 100),
]), '02/04 ATM 100.50 DB\nREFERENCE');
assert.throws(() => pageText([span(' ', 0, 0)]), /Scanned/);
assert.throws(() => pageText([{ ...span('A', 0, 0), dir: 'rtl' }]), /orientation/);

function fakePdf(pages) {
    return {
        cleaned: 0,
        destroyed: false,
        getDocument() {
            return {
                promise: Promise.resolve({
                    numPages: pages.length,
                    getPage: n => ({
                        getTextContent: () => ({ items: pages[n - 1] }),
                        cleanup: () => this.cleaned++,
                    }),
                }),
                destroy: () => { this.destroyed = true; },
            };
        },
    };
}
const valid = fakePdf([[span('First', 0, 0)], [span('Second', 0, 100)]]);
assert.equal(await extractText(valid, new Uint8Array()), 'First\nSecond');
assert.equal(valid.cleaned, 2);
assert.ok(valid.destroyed);
const blank = fakePdf([[span('First', 0, 0)], []]);
await assert.rejects(extractText(blank, new Uint8Array()), /Scanned/);
assert.equal(blank.cleaned, 2);
assert.ok(blank.destroyed);
console.log('PDF layout and extraction lifecycle tests passed');
