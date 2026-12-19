// One worker per session. Termination releases the entire WASM instance.
export function createSession() {
    const worker = new Worker(new URL('./worker.mjs', import.meta.url), { type: 'module' });
    let pending;
    let closed = false;

    function close(reason = new DOMException('Session closed', 'AbortError')) {
        closed = true;
        worker.terminate();
        pending?.reject(reason);
        pending = undefined;
    }

    worker.onerror = worker.onmessageerror = () => close(new Error('Analyzer worker failed'));
    worker.onmessage = ({ data }) => {
        if (!pending) return;
        if (data.error) pending.reject(new Error(data.error));
        else pending.resolve(data.statement);
        pending = undefined;
    };

    return {
        async analyze(text, year) {
            if (closed) throw new Error('Session closed');
            if (pending) throw new Error('Analysis in progress');
            worker.postMessage({ text, year });
            return new Promise((resolve, reject) => { pending = { resolve, reject }; });
        },
        close,
    };
}
