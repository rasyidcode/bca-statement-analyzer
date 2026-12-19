# BCA Statement Analyzer

Build a BCA-only tool for Indonesian users. A user selects a text-based BCA PDF and examines transactions, balances, and charts locally. No AI API, external statement processing, or backend is required for the MVP.

## Working agreements

- Project-local dependencies, including development and test dependencies, may be installed without further confirmation. Ask for explicit confirmation before installing system or global dependencies and explain why they are needed.
- Keep financial data on device. Never commit actual bank statements, extracted personal data, or logs containing them. Use synthetic fixtures. Avoid third-party scripts on the analyzer.
- Keep parsing, validation, classification, and financial calculations in C. Keep native and WebAssembly output consistent. Test the core in C and the JS boundary in Node.
- Preserve monetary precision. JSON money values are strings in hundredths of IDR. Use BigInt for exact arithmetic and preserve account numbers as strings.
- Read engine/README.md and check git status before changing code. Preserve the user's work.

## Handoff as of 2026-12-19

At f938ece on master, the repo contains the engine. Native and Node WebAssembly tests passed. Check the current tree for subsequent work.

- engine/parser.c consumes mutable UTF-8 statement text in layout order. It handles metadata, full Indonesian month names in PERIODE, multiline transactions, running balances and footer reconciliation. A year argument is needed without PERIODE. Support for other layouts is unverified.
- engine/category.c applies rules to descriptions. Unknown rows retain their amounts. Transfers do not necessarily represent income or spending.
- engine/analytics.c calculates daily and category totals, averages and largest transaction indices. engine/cli.c shares JSON output with WebAssembly.
- Run make -C engine test and make -C engine test-wasm. The latter builds the ignored WebAssembly artifacts with emcc and runs Node tests. Native tooling is GCC and GNU Make. No Python test dependency.
- Run make -C engine wasm to generate module.mjs and module.wasm. Import createAnalyzer from engine/wasm/index.mjs, await it once, then call analyze(text, optionalYear). See index.d.mts for the return type. Input is extracted text, never PDF bytes. Limit is 8 MiB and 10,000 transactions.
- Subsequent local work added the WASM session worker and PDF.js extraction. Firefox 154 passed the nine browser checks, including synthetic two-page PDF parity, malformed input and balance failures. Other browsers and real statement layouts remain unverified.
- Use npm ci from the project root, then make -C engine browser-test. Run make -C engine test-layout test-fixture for layout tests and the independent Poppler check (requires pdftotext).

## Frontend progress

The Astro /app/ route uses React, TypeScript and Tailwind. Run npm run dev or npm run build from the root. Both generate public/runtime with local workers and a synthetic PDF. See README.md. Type checks and Firefox tests of the static build passed, including file selection, example data, filtering and clearing.

Next steps include transaction sorting, charts, CSV export and additional layout and browser tests. Keep raw statements out of logs.

## Product direction

Use Astro for future Indonesian SEO pages. The root currently redirects to /app/. Cloudflare Pages is a candidate for hosting. No ads. Potential paid features include Excel export, multi-month comparisons and annual reports. Pricing, authentication, payment services and open-sourcing the engine remain undecided. Keep them outside the MVP.
