import { copyFileSync, mkdirSync, writeFileSync } from 'node:fs';
import { syntheticPdf } from '../engine/tests/browser/fixture.mjs';

// Preserve relative worker URLs. Never copy statement directories wholesale.
const assets = {
    wasm: ['engine/wasm', 'session.mjs', 'worker.mjs', 'index.mjs', 'module.mjs', 'module.wasm'],
    pdf: ['engine/pdf', 'browser.mjs', 'extract.mjs', 'layout.mjs'],
    vendor: ['node_modules/pdfjs-dist/build', 'pdf.mjs', 'pdf.worker.mjs'],
};
for (const [dir, [source, ...files]] of Object.entries(assets)) {
    mkdirSync('public/runtime/' + dir, { recursive: true });
    for (const file of files) copyFileSync(source + '/' + file, 'public/runtime/' + dir + '/' + file);
}
writeFileSync('public/runtime/example.pdf', syntheticPdf());
