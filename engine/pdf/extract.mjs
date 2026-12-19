import { pageText } from './layout.mjs';

// The caller supplies the locally configured PDF.js module. PDF.js may
// transfer ownership of the byte array to its worker.
export async function extractText(pdfjs, data) {
    const task = pdfjs.getDocument({ data, stopAtErrors: true, verbosity: 0 });
    try {
        const document = await task.promise;
        const pages = [];
        const encoder = new TextEncoder();
        let bytes = 0;
        for (let n = 1; n <= document.numPages; ++n) {
            const page = await document.getPage(n);
            try {
                if (page.rotate) throw new Error('Unsupported page rotation');
                const { items } = await page.getTextContent();
                const text = pageText(items);
                bytes += encoder.encode(text).length + (n > 1 ? 1 : 0);
                if (bytes > 8 * 1024 * 1024) throw new RangeError('Statement exceeds 8 MiB');
                pages.push(text);
            } finally {
                page.cleanup();
            }
        }
        return pages.join('\n');
    } finally {
        await task.destroy();
    }
}
