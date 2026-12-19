// PDF text coordinates use a bottom-left origin. Only horizontal, left-to-right
// layouts are supported. Keep bank-specific interpretation in the C parser.
export function pageText(items) {
    const spans = [];
    for (const item of items) {
        if (!item.str?.trim()) continue;
        const [a, b, c, d, x, y] = item.transform;
        if (item.dir !== 'ltr' || a <= 0 || d <= 0 || Math.abs(b) > .01 || Math.abs(c) > .01)
            throw new Error('Unsupported text orientation');
        spans.push({ x, y, end: x + item.width, height: d, text: item.str });
    }
    if (!spans.length) throw new Error('Scanned or empty PDF page');
    spans.sort((a, b) => b.y - a.y);
    const rows = [];
    for (const span of spans) {
        const row = rows.at(-1);
        if (!row || row[0].y - span.y > Math.min(span.height, row[0].height) * .25)
            rows.push([span]);
        else row.push(span);
    }
    return rows.map(row => {
        row.sort((a, b) => a.x - b.x);
        let line = '';
        for (const [i, span] of row.entries()) {
            // Join adjacent glyphs, but separate words and distinct columns.
            if (i && span.x - row[i - 1].end > span.height * .12) line += ' ';
            line += span.text;
        }
        return line.trim().replace(/[ \t]+/g, ' ');
    }).join('\n');
}
