# BCA Statement Analyzer

Arus is a local browser interface for the [C statement engine](engine/README.md).
It reads text-based monthly BCA PDFs. The sample button processes a synthetic
two-page PDF through the same pipeline as the file picker.

## Development

Use Node and npm (tested on Node 26), GNU Make and Emscripten on PATH.

```sh
npm ci
npm run dev
```

Open /app/ at the local address printed by Astro. Run `npm run build` for
type checking and the static site in dist, then `npm run preview` to inspect it.
Serve at the origin root with JavaScript modules and application/wasm enabled.

The dev and build commands run scripts/runtime.mjs after compiling WASM.
Restart dev after changing engine modules. The generated public/runtime folder
contains only the selected engine modules, local PDF.js files and a synthetic
example. Never put personal statements in public, dist or test fixtures.

## Verification

Run `make -C engine test test-wasm test-layout test-fixture` (GCC, Node,
Emscripten and Poppler). See the engine README for the browser tests.

In /app/, select **Coba dengan data contoh**. Expect three transactions,
one deposit and a closing balance of Rp1.389,50.
Select **Masuk** to see the single deposit. **Hapus sesi** returns to file
selection. Use only synthetic data for browser tests.
