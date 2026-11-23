// =============================================================================
//  genterp [tests]                                                     run.mjs
//
//  Runs the wasm32 harness in node: the kit's suite and the core's whole,
//  then the nineteen pinned worlds of 2026-11-13, grown directly and
//  through the core as the stem `world`, and the twelve of 2026-11-11,
//  through the stem by its day, each held to the value it has natively, in
//  32 and in 64 bits. Prints `passed: N   failed: 0` last, as the native suites do.
//
//      node tests/genterp/wasm/run.mjs HARNESS.wasm TEMPLATE [GLUE]
//
//  GLUE is the host the harness was built for: the glue.js that
//  platform/wasm/build.sh wrote beside its archive. Default: genterp's own,
//  platform/wasm/glue.js.
//
//  path:      /tests/genterp/wasm/run.mjs
//  author(s): Samuel 'teer' Neal-Blim                       created: 2026.11.16
// =============================================================================
import fs from 'node:fs';
import path from 'node:path';
import { fileURLToPath, pathToFileURL } from 'node:url';

const [wasmPath, templatePath, gluePath] = process.argv.slice(2);
const HERE = path.dirname(fileURLToPath(import.meta.url));
const { createHost } = await import(pathToFileURL(
  gluePath ? path.resolve(gluePath)
           : path.resolve(HERE, '../../../platform/wasm/glue.js')).href);

if (!wasmPath || !templatePath) {
  console.log('usage: node run.mjs HARNESS.wasm TEMPLATE');
  process.exit(2);
}

// the lines of each pinned world of 2026-11-13, the world genterp grows
// today, and its hash in 32 and in 64 bits
const PINS = [
  [[],
    'c715f102', '86d5a50bb404bf02'],
  [["set terrain.sigma=4"],
    '2e1c1c3c', '8fbff0c6bc27207c'],
  [["set world.seed=99"],
    '702aefaa', 'e5fa79187712af0a'],
  [["set layout.kind=radial"],
    '9b0949ba', '4d28d1fa3fd72b1a'],
  [["set layout.kind=spiral", "set world.stages=-decor"],
    '4e6bb69c', 'b47de1f41177bd9c'],
  [["set water.kind=lakes", "set terrain.ladder=\"tundra swamp|savanna mesa alpine\""],
    '12290897', '9fa91c5d12c619b7'],
  [["set terrain.algebra.relief=3", "set layout.calculus.at=4,-60"],
    '343bb757', '75fdddca8cc3fc37'],
  [["set terrain.c3_m40.lift=6", "set water.c10_m10.state=sea"],
    'ead275d8', 'b644b8c51aeff798'],
  [["set graph.gate_types=nothing", "set road.kind=straight"],
    'db018944', '1271aa49ecbe0844'],
  [["set cosmos.form=system", "set cosmos.algebra.holder=moon", "set cosmos.geometry.tessellation=voxel"],
    '0d3a7525', 'b73a5dd26e6ae065'],
  [["set cosmos.form=systems", "set cosmos.group=area", "set cosmos.tessellation=quad"],
    '6c4392e6', '3f311112d349be06'],
  [["set cosmos.tessellation=points", "set cosmos.resolution=12", "set cosmos.binary=1", "set cosmos.star=blue"],
    'f4089dc6', '30d0ccae048db5e6'],
  [["set layout.kind=trail"],
    '45bc8d0b', '1394ba35b1135feb'],
  [["set layout.kind=trail", "set path.footprint=trail", "set path.gap=0", "set path.linearity=1", "set path.cross=none"],
    '4c25d10b', '6c1bf2743cb1fdeb'],
  [["set layout.kind=trail", "set path.linearity=0", "set path.shortcuts=3", "set path.spurs=5", "set path.footprint=branch", "set path.crossing=around"],
    'fc037645', '47a9498c83532d05'],
  [["set path.footprint=coil", "set path.operations.footprint=line"],
    '7f89226b', '041a4552853716cb'],
  [["set water.kind=none", "set feature.density=3", "set feature.volcanoes=1", "set feature.glaciers=1", "set feature.canyons=1"],
    '8038f180', '739c5c6f24ae7060'],
  [["set layout.kind=trail", "set feature.rivers=4", "set feature.ridge_borders=true", "set feature.c0_m30.place=lake"],
    'b8fbf906', 'c064007666547366'],
  [["set world.stages=-feature"],
    'a2ae67ee', 'ca692994f86d8c0e'],
];

// the world of 2026-11-11's twelve, grown through the stem by its day
const PINS_2026_11_11 = [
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
  const viaStem = host.withStrings([lines.join('\n'), ''],
                                   (p, d) => x.gt_test_pin_stem(p, d));
  const viaWide = hex(x.gt_test_wide_high(), 8) + hex(x.gt_test_wide_low(), 8);

  check(hex(viaStem, 8) === hash,
        `${name} through the stem: ${hex(viaStem, 8)}, not ${hash}`);
  check(viaWide === wide,
        `${name} through the stem: ${viaWide}, not ${wide}`);
}

// the world of 2026-11-11, by its day
for (const [lines, hash, wide] of PINS_2026_11_11) {
  const name = (lines.length ? lines.join('; ') : 'defaults') + ', 2026-11-11';
  const viaDay = host.withStrings([lines.join('\n'), '2026-11-11'],
                                  (p, d) => x.gt_test_pin_stem(p, d));
  const dayWide = hex(x.gt_test_wide_high(), 8) + hex(x.gt_test_wide_low(), 8);

  check(hex(viaDay, 8) === hash, `${name}: ${hex(viaDay, 8)}, not ${hash}`);
  check(dayWide === wide, `${name}: ${dayWide}, not ${wide}`);
}

// a limit (ruling 39 C), held as djinterp's interval (49 A): the world a
// limit grows is the world of the value it holds the default to, here as
// natively
const grow = (lines) => host.withStrings([lines.join('\n')],
                                         (p) => x.gt_test_pin(p));

const held = grow(['set terrain.sigma=3']);
const heldInt = grow(['set terrain.octaves=2']);

check(held !== 0 && grow(['set terrain.sigma=[2..3]']) === held,
      'a real\'s limit holds its value to the nearer end');
check(heldInt !== 0 && grow(['set terrain.octaves=[1..2]']) === heldInt,
      'an int\'s limit holds its value to the nearer end');
check(grow(['set terrain.sigma=9', 'set terrain.sigma=[2..3]']) === held,
      'whatever value is bound under it');

// djinterp's intervals as text, and the sprintf and sscanf they ask for
check(x.gt_test_interval() === 0, 'djinterp\'s intervals written, and ' +
      'sscanf and sprintf, as glibc answers');

x.free(at);
console.log(`passed: ${passed}   failed: ${failed}`);
process.exit(failed === 0 ? 0 : 1);
