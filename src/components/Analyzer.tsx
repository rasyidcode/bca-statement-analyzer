import { explain } from "../diagnostics";
import { useEffect, useRef, useState } from 'react';
import { ArrowRight, BookOpen, Check, FileText, LoaderCircle, LockKeyhole, ShieldCheck, Upload, X } from 'lucide-react';
import type { Statement } from '../../engine/wasm/index.mjs';
import Results from './Results';

type Session = { close(): void; analyze(text: string, year?: number): Promise<Statement> };
type Runtime = {
    createSession(): Session;
    analyzePdf(session: Session, file: Blob, year?: number): Promise<Statement>;
};
async function loadRuntime(): Promise<Runtime> {
    // Absolute URLs keep Vite from adding ?import to public assets in dev.
    const load = (path: string) => {
        const url = new URL('/runtime/' + path, window.location.origin);
        return import(/* @vite-ignore */ url.href);
    };
    const [wasm, pdf] = await Promise.all([load('wasm/session.mjs'), load('pdf/browser.mjs')]);
    return { createSession: wasm.createSession, analyzePdf: pdf.analyzePdf };
}


export default function Analyzer() {
    const input = useRef<HTMLInputElement>(null);
    const help = useRef<HTMLDialogElement>(null);
    const current = useRef<{ session?: Session } | null>(null);
    const [statement, setStatement] = useState<Statement>();
    const [busy, setBusy] = useState(false);
    const [drag, setDrag] = useState(false);
    const [demo, setDemo] = useState(false);
    const [error, setError] = useState('');
    const [retry, setRetry] = useState<Blob>();

    function clear() {
        current.current?.session?.close();
        current.current = null;
        setStatement(undefined);
        setRetry(undefined);
        setBusy(false);
        setError('');
        setDemo(false);
        setDrag(false);
    }
    useEffect(() => {
        window.addEventListener('pagehide', clear);
        return () => {
            window.removeEventListener('pagehide', clear);
            current.current?.session?.close();
            current.current = null;
        };
    }, []);

    async function analyze(file?: Blob, year?: number) {
        clear();
        const job: { session?: Session } = {};
        current.current = job;
        setBusy(true);
        setDemo(!file);
        try {
            const runtime = await loadRuntime();
            const source = file ?? await (await fetch('/runtime/example.pdf')).blob();
            if (current.current !== job) return;
            job.session = runtime.createSession();
            const result = await runtime.analyzePdf(job.session, source, year);
            if (current.current === job) setStatement(result);
        } catch (cause) {
            if (current.current !== job) return;
            if (file && cause instanceof Error && /missing PERIODE before opening balance/.test(cause.message)) setRetry(file);
            else setError(explain(cause));
        } finally {
            job.session?.close();
            if (current.current === job) {
                current.current = null;
                setBusy(false);
            }
        }
    }

    function select(files: FileList) {
        setDrag(false);
        if (files.length === 1) void analyze(files[0]);
        else setError('Pilih satu PDF setiap kali menganalisis.');
    }

    return <>
        <header><div className="wrap flex items-center justify-between">
            <div className="brand"><svg width="38" height="38" viewBox="0 0 38 38" aria-hidden="true">
                <rect width="38" height="38" rx="12" fill="#0a8275"/>
                <path d="M8 23Q12 11 19 17T30 11M8 30Q12 18 19 24T30 18" stroke="white" strokeWidth="3.2" fill="none" strokeLinecap="round"/>
            </svg>Arus</div>
            <button className="help" onClick={() => help.current?.showModal()}><BookOpen size={18}/>Panduan</button>
        </div></header>
        {statement ? <Results data={statement} demo={demo} clear={clear}/> :
        <main className="intro wrap text-center">
            <h1>Analisis <span>e-Statement BCA</span></h1>
            <p className="subtitle">Lihat uang masuk, uang keluar, dan saldo dari laporan bulanan Anda.</p>
            <section className="panel">
                {busy ? <div className="zone" role="status"><LoaderCircle size={40} className="animate-spin text-teal-700"/>
                    <h2>Membaca laporan…</h2><button onClick={clear}>Batalkan</button></div>
                : retry ? <form className="zone" onSubmit={e => {
                    e.preventDefault();
                    void analyze(retry, Number(new FormData(e.currentTarget).get('year')));
                }}><label htmlFor="year">Periode tidak ditemukan. Masukkan tahun laporan.</label>
                    <input id="year" name="year" type="number" min="1000" max="9999" required/>
                    <button className="primary">Lanjutkan</button><button type="button" onClick={clear}>Batalkan</button></form>
                : <>
                    <div className={'zone ' + (drag ? 'drag' : '')}
                        onDragOver={e => { e.preventDefault(); setDrag(true); }}
                        onDragLeave={() => setDrag(false)}
                        onDrop={e => { e.preventDefault(); select(e.dataTransfer.files); }}>
                        <div className="art" aria-hidden="true"><div className="paper"><b>PDF</b><i/><i/><i/></div><div className="seal"><Check size={18} strokeWidth={3}/></div></div>
                        <h2>Tarik dan lepas PDF di sini</h2>
                        <p>Gunakan e-Statement asli dengan teks yang bisa diseleksi.</p>
                        <input ref={input} hidden type="file" accept=".pdf,application/pdf" onChange={e => {
                            if (e.target.files?.length) select(e.target.files);
                            e.target.value = '';
                        }}/>
                        <button className="primary" onClick={() => input.current?.click()}><Upload size={19}/>Pilih file PDF</button>
                    </div>
                    {error && <p role="alert" className="mt-4 text-red-800">{error}</p>}
                    <button className="example" onClick={() => analyze()}><FileText size={17}/>Coba dengan data contoh<ArrowRight size={16}/></button>
                </>}
            </section>
            <p className="privacy"><LockKeyhole size={16}/>PDF diproses di perangkat Anda dan tidak dikirim ke server.</p>
        </main>}
        <dialog ref={help}>
            <div className="flex items-center justify-between"><h2>Panduan penggunaan</h2><button aria-label="Tutup" onClick={() => help.current?.close()}><X/></button></div>
            <ol className="list-decimal pl-5 space-y-3 my-5">
                <li>Siapkan satu PDF e-Statement BCA bulanan tanpa kata sandi. Foto dan hasil pindai belum didukung.</li>
                <li>Pilih file atau tarik ke area PDF. Jika periode tidak terbaca, masukkan tahun laporan.</li>
                <li>Periksa saldo dan transaksi. Pilih “Hapus sesi” setelah selesai.</li>
            </ol>
            <p className="flex gap-2 text-teal-800"><ShieldCheck className="shrink-0"/>Arus bekerja di browser Anda dan tidak menyimpan laporan secara permanen.</p>
        </dialog>
    </>;
}
