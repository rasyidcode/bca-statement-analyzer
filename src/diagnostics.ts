// Only display fixed messages and the engine's line index. PDF errors can
// contain untrusted document content, so never echo the raw exception.
const issues: [RegExp, string, string][] = [
    [/Password/, 'PDF-LOCK', 'PDF terkunci. Pilih salinan tanpa kata sandi.'],
    [/Scanned|empty PDF page/, 'PDF-EMPTY', 'Ada halaman kosong atau hasil pindai. Pilih PDF asli dengan teks yang bisa diseleksi.'],
    [/Invalid PDF/, 'PDF-INVALID', 'File tidak dapat dibaca sebagai PDF. Unduh ulang e-Statement asli.'],
    [/page rotation/, 'PDF-ROTATE', 'Orientasi halaman PDF belum didukung.'],
    [/text orientation/, 'PDF-TEXT', 'Arah teks pada halaman belum didukung.'],
    [/running balance mismatch/, 'BCA-BALANCE', 'Saldo berjalan tidak cocok dengan mutasi yang terbaca.'],
    [/summary mismatch/, 'BCA-TOTAL', 'Total atau jumlah transaksi tidak cocok dengan ringkasan.'],
    [/incomplete summary/, 'BCA-INCOMPLETE', 'Saldo awal atau ringkasan akhir tidak terbaca lengkap. Periksa kelengkapan halaman.'],
    [/unexpected text after summary/, 'BCA-END', 'Ada teks yang tidak dikenali setelah ringkasan.'],
    [/summary/, 'BCA-SUMMARY', 'Format ringkasan akhir belum dikenali.'],
    [/PERIODE|invalid year/, 'BCA-PERIOD', 'Periode laporan tidak terbaca atau berbeda antarhalaman.'],
    [/account number/, 'BCA-NUMBER', 'Nomor rekening tidak terbaca atau berbeda antarhalaman.'],
    [/account holder|account type|branch/, 'BCA-HEADER', 'Informasi rekening tidak terbaca atau berbeda antarhalaman.'],
    [/expected IDR/, 'BCA-IDR', 'Mata uang IDR tidak terdeteksi pada kolom mata uang.'],
    [/date outside|invalid date/, 'BCA-DATE', 'Tanggal tidak valid atau di luar periode laporan.'],
    [/opening balance|SALDO AWAL/, 'BCA-OPEN', 'Baris saldo awal tidak terbaca dengan benar.'],
    [/before first transaction/, 'BCA-FIRST', 'Ada teks di antara saldo awal dan transaksi pertama.'],
    [/continuation amount/, 'BCA-CONT-AMOUNT', 'Nominal pada baris lanjutan belum dapat dicocokkan dengan transaksi.'],
    [/continuation marker/, 'BCA-CONT-MARK', 'Penanda debit atau kredit terpisah dari nominal transaksi.'],
    [/continuation date/, 'BCA-CONT-DATE', 'Tanggal atau kode referensi pada baris lanjutan belum dikenali.'],
    [/oversized continuation/, 'BCA-CONT-LENGTH', 'Keterangan transaksi melebihi 1.023 byte.'],
    [/continuation/, 'BCA-CONT', 'Baris lanjutan transaksi tidak dikenali atau terlalu panjang.'],
    [/invalid amount|amount overflow/, 'BCA-AMOUNT', 'Nominal transaksi tidak dapat dibaca.'],
    [/invalid transaction/, 'BCA-ROW', 'Kolom transaksi tidak terbaca dengan benar.'],
    [/Binary or oversized/, 'BCA-INPUT', 'Teks laporan mengandung karakter yang tidak didukung atau terlalu besar.'],
    [/8 MiB|capacity/, 'BCA-LIMIT', 'Teks melebihi 8 MiB atau jumlah transaksi melebihi 10.000.'],
    [/worker failed|import|fetch/i, 'APP-LOAD', 'Mesin analisis gagal dimuat. Muat ulang halaman dan coba lagi.'],
];

export function explain(error: unknown) {
    const message = error instanceof Error ? error.message : '';
    const line = /^Line (\d+): /.exec(message)?.[1];
    const issue = issues.find(([pattern]) => pattern.test(message));
    const code = issue?.[1] ?? (line ? 'BCA-OTHER' : 'APP-OTHER');
    const detail = issue?.[2] ?? 'Analisis gagal. Coba data contoh untuk memeriksa apakah mesin analisis berfungsi.';
    return detail + ' (' + code + (line ? ', baris teks ' + line : '') + ')';
}
