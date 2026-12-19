import { createSession } from '../../wasm/session.mjs';

const run = document.querySelector('#run');
const clear = document.querySelector('#clear');
const status = document.querySelector('#status');
const checks = document.querySelector('#checks');
let active;

function report(state, message) {
    status.dataset.state = state;
    status.textContent = message;
}

function reset() {
    active?.close();
    active = undefined;
    checks.replaceChildren();
    report('idle', 'Session cleared');
    run.disabled = false;
    clear.disabled = true;
}

clear.onclick = reset;
window.addEventListener('pagehide', reset);

async function expectError(promise, pattern) {
    try {
        await promise;
    } catch (error) {
        if (pattern.test(error.message)) return;
        throw error;
    }
    throw new Error('Expected rejection');
}

run.onclick = async () => {
    reset();
    const session = active = createSession();
    run.disabled = true;
    clear.disabled = false;
    report('running', 'Running tests…');
    function check(ok, label) {
        if (active !== session) throw new Error('Cancelled');
        if (!ok) throw new Error(label);
        const item = document.createElement('li');
        item.textContent = label;
        checks.append(item);
    }
    try {
        const response = await fetch('/fixture.json');
        const { text, expected, pdfExpected } = await response.json();
        if (active !== session) return;
        const matches = result => JSON.stringify(result) === JSON.stringify(expected);
        check(matches(await session.analyze(text, 2018)), 'Full output matches the native CLI');
        await expectError(session.analyze(text), /missing PERIODE/);
        check(true, 'Missing year rejected');
        await expectError(session.analyze(text.replace('100.50', '100.51'), 2018), /balance mismatch/);
        check(true, 'Incorrect running balance rejected');
        check(matches(await session.analyze(text, 2018)), 'Worker recovers after validation errors');
        const { analyzePdf } = await import('/pdf/browser.mjs');
        const sample = kind => fetch('/' + kind + '.pdf').then(response => response.blob());
        const result = await analyzePdf(session, await sample('valid'));
        check(JSON.stringify(result) === JSON.stringify(pdfExpected),
            'Two-page PDF matches native transactions, metadata and analytics');
        await expectError(analyzePdf(session, await sample('blank')), /Scanned or empty/);
        check(true, 'Empty second page rejected');
        await expectError(analyzePdf(session, new Blob(['broken'])), /Invalid PDF/);
        check(true, 'Malformed PDF rejected');
        await expectError(analyzePdf(session, await sample('mismatch')), /balance mismatch/);
        check(true, 'PDF balance error surfaced from C');
        const pending = session.analyze(text, 2018);
        session.close();
        await expectError(pending, /Session closed/);
        await expectError(session.analyze(text, 2018), /Session closed/);
        check(true, 'Closing cancels pending work and prevents reuse');
        report('passed', 'All checks passed · Worker stopped');
    } catch (error) {
        if (active === session) report('failed', 'Test failed: ' + error.message);
    } finally {
        session.close();
        if (active === session) run.disabled = false;
    }
};
