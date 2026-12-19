import { header, syntheticPdf } from './fixture.mjs';
import { execFileSync } from 'node:child_process';
import { readFileSync } from 'node:fs';
import { createServer } from 'node:http';
import { fileURLToPath } from 'node:url';

const root = new URL('../../', import.meta.url);
const read = path => readFileSync(new URL(path, root));
const text = read('tests/sample.txt').toString();
const cli = fileURLToPath(new URL('bca', root));
const reference = (input, args = []) => JSON.parse(execFileSync(cli, args, { input, timeout: 5000 }));
const expected = reference(text, ['2018']);
const pdfExpected = reference(header + text);

// Serve only the smoke test and its dependencies, never the repository.
const files = new Map([
    ['/', ['text/html; charset=utf-8', read('tests/browser/index.html')]],
    ['/fixture.json', ['application/json', JSON.stringify({ text, expected, pdfExpected })]],
    ['/smoke.mjs', ['text/javascript', read('tests/browser/smoke.mjs')]],
    ['/wasm/module.wasm', ['application/wasm', read('wasm/module.wasm')]],
]);
for (const name of ['session', 'worker', 'index', 'module']) {
    const path = 'wasm/' + name + '.mjs';
    files.set('/' + path, ['text/javascript', read(path)]);
}

for (const name of ['pdf', 'pdf.worker']) {
    const file = name + '.mjs';
    files.set('/vendor/' + file, ['text/javascript', read('../node_modules/pdfjs-dist/build/' + file)]);
}
for (const name of ['layout', 'extract', 'browser']) {
    const file = 'pdf/' + name + '.mjs';
    files.set('/' + file, ['text/javascript', read(file)]);
}
for (const kind of ['valid', 'blank', 'mismatch']) {
    files.set('/' + kind + '.pdf', ['application/pdf', syntheticPdf(kind)]);
}

const server = createServer((request, response) => {
    const file = files.get(request.url);
    if (!file) return response.writeHead(404).end();
    response.writeHead(200, { 'Content-Type': file[0], 'Cache-Control': 'no-store' });
    response.end(file[1]);
});
server.listen(0, '127.0.0.1', () => {
    console.log('Open http://127.0.0.1:' + server.address().port + '/ and select Run tests.');
});
