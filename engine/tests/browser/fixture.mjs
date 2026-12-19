// ASCII-only synthetic PDF. Emit columns in reverse order to exercise sorting.
export const header = 'CONTOH NO. REKENING : 0012345678\nPERIODE : APRIL 2018\n';
const columns = 'TANGGAL|KETERANGAN|CBG|MUTASI||SALDO';
const pages = [
    [columns, '01/04|SALDO AWAL||||1,000.00', '02/04|TARIKAN ATM||100.50|DB',
        '03/04|SETORAN|0123|500.00||1,399.50', '|REFERENCE "A"',
        'Bersambung ke Halaman berikut'],
    [columns, '04/04|BIAYA ADM||10.00|DB|1,389.50', 'SALDO AWAL :|||1,000.00',
        'MUTASI CR :|||500.00||1', 'MUTASI DB :|||110.50||2', 'SALDO AKHIR :|||1,389.50'],
];

export function syntheticPdf(kind = 'valid') {
    const objects = [
        '<< /Type /Catalog /Pages 2 0 R >>',
        '<< /Type /Pages /Count 2 /Kids [4 0 R 6 0 R] >>',
        '<< /Type /Font /Subtype /Type1 /BaseFont /Courier >>',
    ];
    for (const [i, rows] of pages.entries()) {
        const lines = [...header.trim().split('\n'), ...rows];
        const x = [30, 110, 260, 330, 410, 470];
        let content = lines.flatMap((line, row) => line.split('|').map((value, col) =>
            value && ('BT /F 10 Tf ' + x[col] + ' ' + (750 - row * 18 + col * 0.1)
                + ' Td (' + value + ') Tj ET\n')).reverse()).join('');
        if (kind === 'blank' && i === 1) content = '';
        if (kind === 'mismatch') content = content.replace('100.50', '100.51');
        objects.push('<< /Type /Page /Parent 2 0 R /MediaBox [0 0 612 792] ' +
            '/Resources << /Font << /F 3 0 R >> >> /Contents ' + (5 + i * 2) + ' 0 R >>',
            '<< /Length ' + content.length + ' >>\nstream\n' + content + 'endstream');
    }
    let pdf = '%PDF-1.4\n';
    let table = 'xref\n0 8\n0000000000 65535 f \n';
    objects.forEach((body, index) => {
        table += String(pdf.length).padStart(10, '0') + ' 00000 n \n';
        pdf += (index + 1) + ' 0 obj\n' + body + '\nendobj\n';
    });
    return Buffer.from(pdf + table + 'trailer\n<< /Size 8 /Root 1 0 R >>\nstartxref\n'
        + pdf.length + '\n%%EOF\n');
}
