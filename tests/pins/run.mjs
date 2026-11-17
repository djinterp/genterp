// =============================================================================
//  hexcourse [pins]                                                   run.mjs
//
//  The pinned worlds, checked: every variant in pins.json grown from the
//  template by a build, and its hash compared with the one pinned for a
//  world, named by the day of the genterp that grows it. No browser; node alone. Exits 0 when every hash is the
//  pinned one, 1 on any difference, 2 when the build could not be run.
//
//      node tests/pins/run.mjs --wasm HOST.wasm                 a host's module
//      node tests/pins/run.mjs --tool out/genterp               genterp's own tool
//      node tests/pins/run.mjs --app-tool HOST_TOOL             a host's tool
//
//      --world W        the world whose pins are checked, by its day, as
//                       2026-11-13 (default: the file's "current"); "any"
//                       names the world the build matches, if it matches one
//                       whole
//      --pins FILE      the pins (default: pins.json beside this file)
//      --template FILE  the template (default: the first of the file's paths
//                       that exists)
//      --glue FILE      genterp's glue.js, for --wasm (default: found beside)
//      --prefix P       the module's exports are P + init, load, ... (default
//                       hc_; genterp's own pins module, module.c, has pin_)
//      --only ID[,ID]   these variants alone
//      --json           the result as JSON on standard output
//      --record W       write what the build gives as world W's pins; a pin
//                       that exists and differs is refused (--force rewrites)
//
//  This file stands alone so that it can move with pins.json (HX2): it
//  imports nothing of hexcourse's. What it asks of a wasm module is eight
//  exports, named in MODULE below; what it asks of a tool is that it reads
//  console lines from standard input and that `world` prints "hash" and
//  eight hexadecimal digits.
//
//  path:      /tests/pins/run.mjs
//  author(s): Samuel 'teer' Neal-Blim                       created: 2026.11.16
// =============================================================================
import fs from 'node:fs';
import path from 'node:path';
import crypto from 'node:crypto';
import { spawnSync } from 'node:child_process';
import { fileURLToPath, pathToFileURL } from 'node:url';

const HERE = path.dirname(fileURLToPath(import.meta.url));

// what --wasm calls, by what each does. hexcourse's module names them hc_*;
// another module's names go here, or in --names init=...,load=...
const MODULE = {
  init: 'hc_init',       // () -> 0 when the module is ready
  load: 'hc_load',       // (text, bytes) -> 0 when the template grew a world
  run: 'hc_run',         // (line) -> 0 ok, 1 no such command, 2 failed
  hash: 'hc_hash',       // () -> the world's hash, 32 bits
  reply: 'hc_reply',     // () -> the last line's reply
  error: 'hc_error',     // () -> why a load failed
  length: 'hc_length',   // () -> the length of the text last returned
  alloc: 'malloc',       // and free, memory: the module's own
};
// where genterp's glue.js is, from here: in hexcourse, and in genterp's tests
const GLUE = ['../genterp/platform/wasm/glue.js', '../../platform/wasm/glue.js', '../platform/wasm/glue.js'];

// ---------------------------------------------------------------------------
//  Arguments
// ---------------------------------------------------------------------------
function arguments_(argv) {
  const a = { world: null, pins: path.join(HERE, 'pins.json'), only: null, names: {} };
  const flags = new Set(['--json', '--force', '--help']);
  for (let i = 0; i < argv.length; i++) {
    const k = argv[i];
    if (!k.startsWith('--')) throw new Error(`an argument that is no option: ${k}`);
    if (flags.has(k)) { a[k.slice(2)] = true; continue; }
    const v = argv[++i];
    if (v === undefined) throw new Error(`${k} needs a value`);
    if (k === '--only') a.only = v.split(',');
    else if (k === '--names') for (const p of v.split(',')) { const [n, e] = p.split('='); a.names[n] = e; }
    else if (k === '--prefix') a.prefix = v;
    else a[k.slice(2).replace(/-(\w)/g, (_, c) => c.toUpperCase())] = v;
  }
  return a;
}

const hex8 = (n) => (n >>> 0).toString(16).padStart(8, '0');
const sha256 = (bytes) => crypto.createHash('sha256').update(bytes).digest('hex');

// ---------------------------------------------------------------------------
//  The builds: each grows one variant from nothing and gives its hash
// ---------------------------------------------------------------------------
/*
  wasmBuild: a module, instantiated anew for every variant, so that no
  variant sees another's bindings.
*/
async function wasmBuild(file, gluePath, names) {
  const bytes = fs.readFileSync(file);
  const module = await WebAssembly.compile(bytes);
  const glue = gluePath ? path.resolve(gluePath) : GLUE.map((g) => path.resolve(HERE, g)).find((g) => fs.existsSync(g));
  if (!glue) throw new Error('genterp\'s glue.js was not found: name it with --glue');
  const { createHost } = await import(pathToFileURL(glue).href);
  const n = { ...MODULE, ...names };
  const enc = new TextEncoder();
  return {
    what: `wasm ${path.relative(process.cwd(), file)} (${bytes.length} bytes, sha256 ${sha256(bytes).slice(0, 16)})`,
    engine: `wasm32 in node ${process.versions.node} (V8 ${process.versions.v8})`,
    async grow(template, lines) {
      const host = createHost({ env: {} });
      const { exports: x } = await WebAssembly.instantiate(module, host.imports);
      host.attach({ exports: x });
      for (const [what, name] of Object.entries(n)) {
        if (typeof x[name] !== 'function') throw new Error(`the module has no export ${name} (${what})`);
      }
      const text = (ptr) => host.readString(ptr, x[n.length]());
      const withText = (str, fn) => {
        const b = enc.encode(str);
        const ptr = x[n.alloc](b.length + 1);
        const u8 = host.u8();
        u8.set(b, ptr);
        u8[ptr + b.length] = 0;
        try { return fn(ptr, b.length); } finally { x.free(ptr); }
      };
      if (x[n.init]() !== 0) throw new Error('the module did not start');
      if (withText(template, (p, len) => x[n.load](p, len)) !== 0) throw new Error('the template did not load: ' + text(x[n.error]()));
      for (const line of lines) {
        const status = withText(line, (p) => x[n.run](p));
        if (status !== 0) return { refused: `"${line}": ${text(x[n.reply]()).trim() || 'no such command'}` };
      }
      const hash = hex8(x[n.hash]());
      withText('get world.seed', (p) => x[n.run](p));
      return { hash, seed: seedOf(text(x[n.reply]())) };
    },
  };
}

/*
  toolBuild: a native tool, run once for every variant, its lines on
  standard input. Its environment is empty, so no setting arrives but the
  variant's lines. genterp's tool echoes each line after "> " and answers
  an accepted set with "NAME = VALUE" or a regrown world; hexcourse's exits
  1 when a line failed. Either way a refused line is named.
*/
function toolBuild(file, args) {
  return {
    what: `tool ${path.relative(process.cwd(), file)}`,
    engine: `native ${process.arch} ${process.platform}`,
    async grow(template, lines, templatePath) {
      const input = [...lines, 'world', 'get world.seed', ''].join('\n');
      const r = spawnSync(file, [templatePath, ...args], { input, encoding: 'utf8', env: {} });
      if (r.error) throw new Error(`${file} did not run: ${r.error.message}`);
      const out = r.stdout;
      const hashes = [...out.matchAll(/\bhash ([0-9a-f]{8})\b/g)];
      if (!hashes.length) return { refused: (out + r.stderr).trim().split('\n').pop() || `exit ${r.status}` };
      let refused = null;
      const echoed = out.split(/^> /m).slice(1);
      if (echoed.length) {
        for (const part of echoed.slice(0, lines.length)) {
          const [line, ...reply] = part.replace(/\n$/, '').split('\n');
          const name = /^(?:set|unset)\s+([^=\s]+)/.exec(line);
          const accepted = !reply.length || reply.some((l) => /^world [0-9a-f]{8}$/.test(l))
            || (name && reply[0].startsWith(name[1] + ' = ')) || !name;
          if (!accepted) { refused = `"${line}": ${reply[0]}`; break; }
        }
      } else if (r.status !== 0) {
        refused = out.split('\n').find((l) => l && !/ = |^cells |^cosmos: |^extent /.test(l)) || `exit ${r.status}`;
      }
      if (refused) return { refused };
      return { hash: hashes[hashes.length - 1][1], seed: seedOf(out) };
    },
  };
}

function seedOf(reply) {
  const m = /world\.seed = (\S+)/.exec(reply);
  return m ? (/^\d+$/.test(m[1]) ? Number(m[1]) : m[1]) : null;
}

// ---------------------------------------------------------------------------
//  Main
// ---------------------------------------------------------------------------
const USAGE = 'node tests/pins/run.mjs (--wasm MODULE | --tool GENTERP_TOOL | --app-tool HEXCOURSE_TOOL) [--world W|any] '
  + '[--pins FILE] [--template FILE] [--glue FILE] [--prefix P] [--only ID,ID] [--json] [--record W [--force]]';

async function main() {
  let a;
  try { a = arguments_(process.argv.slice(2)); } catch (e) { console.error(e.message + '\n' + USAGE); return 2; }
  if (a.help || !(a.wasm || a.tool || a.appTool)) { console.error(USAGE); return a.help ? 0 : 2; }

  const file = JSON.parse(fs.readFileSync(a.pins, 'utf8'));
  if (file.form !== 'pins/1') { console.error(`${a.pins}: not pins/1`); return 2; }
  const base = path.dirname(path.resolve(a.pins));
  const candidates = a.template ? [path.resolve(a.template)] : file.template.paths.flatMap((p) => [path.resolve(base, p), path.resolve(base, '..', p)]);
  const templatePath = candidates.find((p) => fs.existsSync(p));
  if (!templatePath) { console.error('the template was not found: name it with --template'); return 2; }
  const templateBytes = fs.readFileSync(templatePath);
  const sameTemplate = sha256(templateBytes) === file.template.sha256;

  let build;
  try {
    // --prefix pin_ names a module's exports as genterp's own pins module does
    const names = a.prefix ? Object.fromEntries(Object.entries(MODULE).filter(([, n]) => n.startsWith('hc_')).map(([k, n]) => [k, a.prefix + n.slice(3)])) : {};
    build = a.wasm ? await wasmBuild(a.wasm, a.glue, { ...names, ...a.names })
      : a.tool ? toolBuild(a.tool, ['--console']) : toolBuild(a.appTool, []);
  } catch (e) { console.error(e.message); return 2; }

  const world = a.record || a.world || file.current;
  const pinned = (w) => new Map(file.pins.filter((p) => p.world === w).map((p) => [p.variant, p.hash]));
  const variants = file.variants.filter((v) => !a.only || a.only.includes(v.id));
  const say = a.json ? () => {} : (s) => console.log(s);

  say(`${build.what}`);
  say(`template ${path.relative(process.cwd(), templatePath)}${sameTemplate ? '' : '  ** NOT the pinned template: its hashes mean nothing here **'}`);

  // every variant, grown
  const got = [];
  for (const v of variants) {
    try { got.push({ id: v.id, lines: v.lines, ...(await build.grow(templateBytes.toString('utf8'), v.lines, templatePath)) }); }
    catch (e) { console.error(`${v.id}: ${e.message}`); return 2; }
  }

  // which world to hold them to
  let against = world;
  if (world === 'any') {
    const whole = file.worlds.map((w) => w.world).filter((w) => {
      const pins = pinned(w);
      const mine = got.filter((g) => pins.has(g.id));
      return mine.length > 0 && mine.every((g) => g.hash === pins.get(g.id));
    });
    against = whole[0] || file.current;
    say(whole.length ? `this build grows world ${whole.join(' and ')}, whole` : `this build grows no pinned world whole; shown against world ${against}`);
  }
  const pins = pinned(against);
  if (!a.record && !file.worlds.some((w) => w.world === against)) { console.error(`pins.json has no world ${against}`); return 2; }

  let differ = 0;
  const rows = got.filter((g) => a.record || pins.has(g.id)).map((g) => {
    const want = pins.get(g.id) || null;
    const ok = a.record ? true : g.hash === want;
    if (!ok) differ++;
    return { variant: g.id, world: against, pinned: want, got: g.hash || null, seed: g.seed ?? null, refused: g.refused || null, ok };
  });
  const skipped = got.length - rows.length;

  if (a.record) return record(a, file, rows, build, say);

  if (a.json) console.log(JSON.stringify({ build: build.what, engine: build.engine, world: against, sameTemplate, differ, rows }, null, 2));
  else {
    const w = Math.max(...rows.map((r) => r.variant.length), 7);
    say(`${'variant'.padEnd(w)}  world  pinned    got       `);
    for (const r of rows) {
      const note = r.ok ? '' : r.refused ? `REFUSED ${r.refused}` : 'DIFFERS';
      say(`${r.variant.padEnd(w)}  ${String(against).padEnd(5)}  ${(r.pinned || '--').padEnd(8)}  ${(r.got || '--').padEnd(8)}  ${note}`);
    }
    const held = rows.filter((r) => r.ok).length;
    const rest = skipped ? `; ${skipped} variants have no pin in world ${against}` : '';
    say(differ ? `${differ} of ${rows.length} DIFFER from world ${against}'s pins (${build.engine})${rest}`
      : `${held} of ${held} pins of world ${against} held (${build.engine})${rest}`);
  }
  return differ || !sameTemplate ? 1 : 0;
}

/*
  record: what the build gives, written as a world's pins. A pin never
  changes quietly: one that exists and differs stops the write, with both
  hashes, unless --force says the change is meant.
*/
function record(a, file, rows, build, say) {
  const moved = rows.filter((r) => r.pinned && r.got && r.pinned !== r.got);
  for (const r of moved) console.error(`${r.variant}: world ${a.record} pins ${r.pinned}, this build gives ${r.got}`);
  if (moved.length && !a.force) { console.error(`${moved.length} pins would move: nothing written (--force to rewrite them)`); return 1; }
  file.pins = file.pins.filter((p) => !(p.world === a.record && rows.some((r) => r.variant === p.variant)));
  for (const r of rows) {
    if (!r.got) { say(`${r.variant}: refused by this build (${r.refused}); no pin`); continue; }
    file.pins.push({ variant: r.variant, world: a.record, hash: r.got });
    const v = file.variants.find((x) => x.id === r.variant);
    if (v && r.seed !== null && v.seed === undefined) v.seed = r.seed;
  }
  const order = new Map(file.variants.map((v, i) => [v.id, i]));
  file.pins.sort((p, q) => String(p.world).localeCompare(String(q.world)) || order.get(p.variant) - order.get(q.variant));
  if (!file.worlds.some((w) => w.world === a.record)) file.worlds.push({ world: a.record, genterp: '', taken: build.engine });
  fs.writeFileSync(a.pins, write(file));
  say(`${rows.filter((r) => r.got).length} pins of world ${a.record} written to ${a.pins} from ${build.what}`);
  return 0;
}

// the file as it is kept: a variant and a pin to a line, so a diff shows one
function write(file) {
  const line = (o) => '{ ' + Object.entries(o).map(([k, v]) => `"${k}": ${Array.isArray(v) ? '[' + v.map((x) => JSON.stringify(x)).join(', ') + ']' : JSON.stringify(v)}`).join(', ') + ' }';
  const { variants, pins, ...head } = file;
  const body = JSON.stringify(head, null, 2).replace(/\n\}$/, '');
  return `${body},\n  "variants": [\n${variants.map((v) => '    ' + line(v)).join(',\n')}\n  ],\n  "pins": [\n${pins.map((p) => '    ' + line(p)).join(',\n')}\n  ]\n}\n`;
}

process.exit(await main());
