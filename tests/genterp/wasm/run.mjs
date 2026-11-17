// =============================================================================
//  genterp [tests]                                                     run.mjs
//
//  Runs the wasm32 harness in node: the kit's suite and the core's whole,
//  then the twelve pinned worlds, grown directly and through the core as
//  the stem `world`, each held to the value it has natively, in 32 and in 64
//  bits. Prints `passed: N   failed: 0` last, as the native suites do.
//
//      node tests/genterp/wasm/run.mjs HARNESS.wasm TEMPLATE
//
//  path:      /tests/genterp/wasm/run.mjs
//  author(s): Samuel 'teer' Neal-Blim                       created: 2026.11.16
// =============================================================================
import fs from 'node:fs';
import { createHost } from '../../../platform/wasm/glue.js';

const [wasmPath, templatePath] = process.argv.slice(2);

if (!wasmPath || !templatePath) {
  console.log('usage: node run.mjs HARNESS.wasm TEMPLATE');
  process.exit(2);
}

// the lines of each pinned world, and its hash in 32 and in 64 bits
const PINS = [
  [[], '3edd878b', '58de7068b6970beb'],
  [['set terrain.sigma=4'], '9c53bdfa', '60c277bb56df507a'],
  [['set world.seed=99'], '077a47eb', 'b9d2bd39a1c1766b'],
  [['set layout.kind=radial'], '87172de2', '15d0094b6da5ad22'],
  [['set layout.kind=spiral', 'set world.stages=-decor'],
    '66f83616', 'd6b699a545c10336'],
  [['set water.kind=lakes',
    'set terrain.ladder="tundra swamp|savanna mesa alpine"'],
    'e30a11de', 'e275a07bf3ad807e'],
  [['set terrain.algebra.relief=3', 'set layout.calculus.at=4,-60'],
    '909b2ba1', 'dac2934cc58fd821'],
  [['set terrain.c3_m40.lift=6', 'set water.c10_m10.state=sea'],
    '53ec71a9', '96f421cdaf14e1a9'],
  [['set graph.gate_types=nothing', 'set road.kind=straight'],
    '6e5119fd', 'd31be30b9c41c75d'],
  [['set cosmos.form=system', 'set cosmos.algebra.holder=moon',
    'set cosmos.geometry.tessellation=voxel'],
    '15276ff5', 'e1f72ab15bedaff5'],
  [['set cosmos.form=systems', 'set cosmos.group=area',
    'set cosmos.tessellation=quad'],
    '74cdca7c', '9111dff733c11c1c'],
  [['set cosmos.tessellation=points', 'set cosmos.resolution=12',
    'set cosmos.binary=1', 'set cosmos.star=blue'],
    'ef8a0f3b', '66ed21c52a5a7cdb'],
];

const hex = (n, width) => (n >>> 0).toString(16).padStart(width, '0');

let said = '';
const host = createHost({ write: (text) => { said += text; } });
const { instance } = await WebAssembly.instantiate(
  fs.readFileSync(wasmPath), host.imports);

host.attach(instance);

const x = instance.exports;
let passed = 0;
let failed = 0;

const check = (ok, what) => {
  if (ok) {
    passed += 1;
  } else {
    failed += 1;
    console.log(`FAIL ${what}`);
  }
};

// the kit's suite: its own count, from its last line
const kitStatus = x.gt_test_kit();
const kitLine = /passed: (\d+) {3}failed: (\d+)/.exec(said);

if (kitStatus !== 0 || !kitLine) {
  process.stdout.write(said);
}

check(kitStatus === 0, 'the kit\'s suite');
console.log(`kit ${kitLine ? kitLine[0] : 'said nothing'}`);

// the core's suite, the same way
said = '';

const coreStatus = x.gt_test_core();
const coreLine = /passed: (\d+) {3}failed: (\d+)/.exec(said);

if (coreStatus !== 0 || !coreLine) {
  process.stdout.write(said);
}

check(coreStatus === 0, 'the core\'s suite');
console.log(`core ${coreLine ? coreLine[0] : 'said nothing'}`);

// the pinned worlds
const template = fs.readFileSync(templatePath);
const at = x.malloc(template.length + 1);

host.u8().set(template, at);
host.u8()[at + template.length] = 0;
check(x.gt_test_load(at, template.length) === 0, 'loading the template');

for (const [lines, hash, wide] of PINS) {
  const got = host.withStrings([lines.join('\n')], (p) => x.gt_test_pin(p));
  const gotWide = hex(x.gt_test_wide_high(), 8) + hex(x.gt_test_wide_low(), 8);
  const name = lines.length ? lines.join('; ') : 'defaults';

  check(hex(got, 8) === hash, `${name}: ${hex(got, 8)}, not ${hash}`);
  check(gotWide === wide, `${name}: ${gotWide}, not ${wide}`);

  // and through the core, as the stem `world`
  const viaStem = host.withStrings([lines.join('\n')],
                                   (p) => x.gt_test_pin_stem(p));
  const viaWide = hex(x.gt_test_wide_high(), 8) + hex(x.gt_test_wide_low(), 8);

  check(hex(viaStem, 8) === hash,
        `${name} through the stem: ${hex(viaStem, 8)}, not ${hash}`);
  check(viaWide === wide,
        `${name} through the stem: ${viaWide}, not ${wide}`);
}

x.free(at);
console.log(`passed: ${passed}   failed: ${failed}`);
process.exit(failed === 0 ? 0 : 1);
