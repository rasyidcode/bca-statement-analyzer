import * as pdfjs from '../vendor/pdf.mjs';
import { extractText } from './extract.mjs';

pdfjs.GlobalWorkerOptions.workerSrc = new URL('../vendor/pdf.worker.mjs', import.meta.url).href;

export async function analyzePdf(session, file, year) {
    const data = new Uint8Array(await file.arrayBuffer());
    let text;
    try {
        text = await extractText(pdfjs, data);
    } catch (error) {
        if (error.name === 'PasswordException') throw new Error('Password-protected PDF');
        if (error.name === 'InvalidPDFException') throw new Error('Invalid PDF');
        throw error;
    }
    return session.analyze(text, year);
}
