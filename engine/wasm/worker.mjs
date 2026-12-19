import { createAnalyzer } from './index.mjs';

let ready;
self.onmessage = async ({ data: { text, year } }) => {
    try {
        ready ??= createAnalyzer();
        const analyze = await ready;
        self.postMessage({ statement: analyze(text, year) });
    } catch (error) {
        self.postMessage({ error: error.message || 'Statement analysis failed' });
    }
};
