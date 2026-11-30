// =============================================================================
//  genterp [tests]                                              glue_reals.mjs
//
//  The wasm glue's printf of a real (platform/wasm/glue.js, formatReal)
//  held to the C library's, case by case (HX8): %f, %e and %g, upper and
//  lower case, the flags + space #, precisions from 0 to 30, over doubles
//  of random bits, of every scale, short decimals, and exact ties (a value
//  with few binary digits written at the precision that halves it). The
//  oracle is printf_oracle.c, built natively.
//
//      node tests/genterp/wasm/glue_reals.mjs ORACLE [CASES]
//
//  Exits 0 when every case is the same text, 1 otherwise; prints
//  `passed: N   failed: M` last.
//
//  path:      /tests/genterp/wasm/glue_reals.mjs
//  author(s): Samuel 'teer' Neal-Blim                       created: 2026.11.17
// =============================================================================

import path from 'node:path';
import { spawnSync } from 'node:child_process';
import { fileURLToPath, pathToFileURL } from 'node:url';

const HERE = path.dirname(fileURLToPath(import.meta.url));
const { formatReal } = await import(
  pathToFileURL(path.resolve(HERE, '../../../platform/wasm/glue.js')).href);

const oracle = process.argv[2];
const count = Number(process.argv[3] || 200000);
if (!oracle) { console.error('usage: glue_reals.mjs ORACLE [CASES]'); process.exit(2); }

// xorshift64*, seeded: the same cases every run
let state = 0x9e3779b97f4a7c15n;
const MASK = (1n << 64n) - 1n;
function next() {
  state ^= state >> 12n; state ^= (state << 25n) & MASK; state ^= state >> 27n;
  return (state * 0x2545f4914f6cdd1dn) & MASK;
}
const view = new DataView(new ArrayBuffer(8));
const ofBits = (b) => { view.setBigUint64(0, b); return view.getFloat64(0); };
const bitsOf = (v) => { view.setFloat64(0, v); return view.getBigUint64(0); };

const LETTERS = ['f', 'e', 'g', 'F', 'E', 'G'];
const cases = [];
for (let i = 0; i < count; ++i) {
  const r = next();
  let v;
  switch (i % 5) {
    case 0: v = ofBits(r); break;                                        // any bits
    case 1: v = Number(r >> 11n) * 2 ** (Number(r % 600n) - 300 - 53); break;  // every scale
    case 2: v = Number(r % 1000000n) / 1000 * (r & 1n ? -1 : 1); break;   // short decimals
    case 3: v = Number(r % 4096n) / 2 ** Number((r >> 20n) % 40n); break;  // few binary digits: ties
    default: v = Number(r % 100000000n) + 0.5; break;                    // halves
  }
  if (!Number.isFinite(v)) v = Number(r % 1000n) / 8;
  const letter = LETTERS[Number((r >> 32n) % 6n)];
  const lower = letter.toLowerCase();
  const big = Math.abs(v) >= 1e30 || Math.abs(v) < 1e-30;
  const precision = Number((r >> 40n) % (lower === 'f' && big ? 4n : 31n));
  const flags = Number((r >> 48n) % 8n) & (Number((r >> 52n) % 4n) === 0 ? 7 : 4);
  cases.push({ letter, precision, flags, v });
}

const input = cases.map((c) =>
  `${c.letter} ${c.precision} ${c.flags} ${bitsOf(c.v).toString(16)}`).join('\n') + '\n';
const run = spawnSync(oracle, [], { input, encoding: 'utf8', maxBuffer: 1 << 28 });
if (run.status !== 0) { console.error('the oracle did not run'); process.exit(2); }
const said = run.stdout.split('\n');

let passed = 0, failed = 0;
cases.forEach((c, i) => {
  const glue = formatReal(c.v, c.letter.charCodeAt(0), c.precision, c.flags);
  if (glue === said[i]) passed += 1;
  else {
    failed += 1;
    if (failed <= 12) console.log(`FAIL %${c.flags & 1 ? '+' : ''}${c.flags & 2 ? ' ' : ''}${c.flags & 4 ? '#' : ''}.${c.precision}${c.letter} of ${c.v}: glue ${glue}, C ${said[i]}`);
  }
});
console.log(`passed: ${passed}   failed: ${failed}`);
process.exit(failed === 0 ? 0 : 1);
