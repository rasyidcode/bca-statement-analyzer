import { useState } from 'react';
import { ArrowDownLeft, ArrowUpRight, Wallet, Search, Trash2 } from 'lucide-react';
import type { Statement } from '../../engine/wasm/index.mjs';

const formatter = new Intl.NumberFormat('id-ID');
function rupiah(value: string) {
    const amount = BigInt(value);
    const abs = amount < 0n ? -amount : amount;
    const fraction = abs % 100n;
    return (amount < 0n ? '−' : '') + 'Rp' + formatter.format(abs / 100n)
        + (fraction ? ',' + String(fraction).padStart(2, '0') : '');
}

export default function Results({ data, demo, clear }: {
    data: Statement; demo: boolean; clear: () => void;
}) {
    const [query, setQuery] = useState('');
    const [direction, setDirection] = useState('');
    const [page, setPage] = useState(0);
    const term = query.trim().toLowerCase();
    const rows = data.transactions.filter(t => (!direction || t.type === direction)
        && t.description.toLowerCase().includes(term));
    const size = 25;
    const cards = [
        { label: 'Saldo akhir', amount: data.closing, Icon: Wallet },
        { label: 'Uang masuk', amount: data.credits, Icon: ArrowDownLeft },
        { label: 'Uang keluar', amount: data.debits, Icon: ArrowUpRight },
    ];
    return <main className="wrap py-10">
        <div className="flex flex-wrap items-center justify-between gap-4">
            <div><p className="text-teal-800 font-bold text-sm">{demo && 'DATA CONTOH · '}{data.period || 'LAPORAN BCA'}
                {data.account.number && ' · •••• ' + data.account.number.slice(-4)}</p>
                <h1 className="mt-2">Ringkasan rekening</h1></div>
            <button className="help" onClick={clear}><Trash2 size={17}/>Hapus sesi</button>
        </div>
        <div className="grid md:grid-cols-3 gap-4 mt-7">
            {cards.map(({label, amount, Icon}) => <section key={label} className="card">
                <div className="flex items-center gap-2"><Icon size={19}/>{label}</div>
                <strong>{rupiah(amount)}</strong>
            </section>)}
        </div>
        <p className="my-5 text-sm">Saldo awal {rupiah(data.opening)} · Perubahan bersih {rupiah(data.analytics.net)}</p>
        <section className="ledger">
            <div className="flex flex-wrap gap-3 items-center p-5">
                <h2 className="mr-auto">Transaksi ({rows.length})</h2>
                <label className="relative"><Search size={16} className="absolute left-3 top-3"/>
                    <input aria-label="Cari transaksi" type="search" placeholder="Cari transaksi" value={query}
                        onChange={e => { setQuery(e.target.value); setPage(0); }}/></label>
                <select aria-label="Jenis transaksi" value={direction} onChange={e => { setDirection(e.target.value); setPage(0); }}>
                    <option value="">Semua jenis</option><option value="credit">Masuk</option><option value="debit">Keluar</option>
                </select>
            </div>
            <div className="overflow-x-auto">
                <table><thead><tr><th>Tanggal</th><th>Keterangan</th><th>Mutasi</th><th>Saldo</th></tr></thead>
                <tbody>{rows.slice(page * size, (page + 1) * size).map((t,i) =>
                    <tr key={i}><td>{t.date.split('-').reverse().join('/')}</td><td>{t.description}</td>
                    <td className={t.type === 'credit' ? 'text-teal-700' : 'text-rose-700'}>
                        {t.type === 'credit' ? '+' : '−'}{rupiah(t.amount)}</td><td>{rupiah(t.balance)}</td></tr>)}
                </tbody></table>
            </div>
            {!rows.length && <p className="p-6 text-center">Tidak ada transaksi yang sesuai.</p>}
            {rows.length > size && <div className="flex justify-between items-center p-4">
                <button disabled={!page} onClick={() => setPage(page - 1)}>Sebelumnya</button>
                {page + 1} / {Math.ceil(rows.length / size)}
                <button disabled={(page + 1) * size >= rows.length} onClick={() => setPage(page + 1)}>Berikutnya</button>
            </div>}
        </section>
    </main>;
}
