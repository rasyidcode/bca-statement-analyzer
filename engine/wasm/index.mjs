import createModule from './module.mjs';

// Each instance has its own input buffer and synchronous output handlers.
export async function createAnalyzer() {
    let output = '', diagnostic = '';
    const module = await createModule({
        print(line) { output = line; },
        printErr(line) { diagnostic = line; },
    });
    const encoder = new TextEncoder();
    const start = module._bca_input();
    const limit = module._bca_limit();

    return function analyze(text, year) {
        if (typeof text !== 'string') throw new TypeError('Expected statement text');
        if (year !== undefined && (!Number.isInteger(year) || year < 1000 || year > 9999))
            throw new RangeError('Expected a four-digit year');
        const buffer = module.HEAPU8.subarray(start, start + limit);
        const { read, written } = encoder.encodeInto(text, buffer);
        try {
            if (read !== text.length) throw new RangeError('Statement exceeds 8 MiB');
            const status = module._bca_run(written, year ?? 0);
            if (status) throw new Error(diagnostic || 'Statement analysis failed');
            return JSON.parse(output);
        } finally {
            module.HEAPU8.fill(0, start, start + written);
            output = diagnostic = '';
        }
    };
}
