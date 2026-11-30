// =============================================================================
//  genterp [platform]                                                  glue.js
//
//  The host side of genterp's wasm32 build: the three imports its C library
//  asks for (real formatting, real reading, the environment), and a small
//  wrapper that moves strings across the boundary. Runs in a browser and in
//  node alike; nothing here knows about worlds.
//
//  path:      /platform/wasm/glue.js
//  author(s): Samuel 'teer' Neal-Blim                       created: 2026.11.10
// =============================================================================

const enc = new TextEncoder();
const dec = new TextDecoder();

// ---------------------------------------------------------------------------
//  printf's real conversions (%f %e %g, upper-case forms, flags + space #).
//  Every digit is made from the double's exact value, in BigInt, and an
//  exact tie goes to the even digit, as C's printf does on Linux, macOS and
//  Windows since 10's 2004 update (HX8). ECMAScript's toFixed and
//  toExponential take the larger digit on a tie, so they are not used.
// ---------------------------------------------------------------------------
const VIEW = new DataView(new ArrayBuffer(8));
const TEN = 10n;

// a finite a >= 0 as m * 2^e exactly, m a BigInt
function exact(a) {
  VIEW.setFloat64(0, a);
  const hi = VIEW.getUint32(0), lo = VIEW.getUint32(4);
  const bits = (hi >>> 20) & 0x7ff;
  const m = (BigInt(hi & 0xfffff) << 32n) | BigInt(lo);
  return bits === 0 ? { m, e: -1074 } : { m: m | (1n << 52n), e: bits - 1075 };
}
// a * 10^k rounded to a whole number, a tie to the even one
function scaled(x, k) {
  let num = x.m, den = 1n;
  if (x.e >= 0) num <<= BigInt(x.e); else den <<= BigInt(-x.e);
  if (k >= 0) num *= TEN ** BigInt(k); else den *= TEN ** BigInt(-k);
  const q = num / den, r2 = (num % den) * 2n;
  return (r2 > den || (r2 === den && (q & 1n) === 1n)) ? q + 1n : q;
}
// the decimal exponent of a > 0: 10^X <= a < 10^(X+1)
function decade(x, a) {
  let X = Math.floor(Math.log10(a));
  const below = (k) => { // a < 10^k, exactly
    let num = x.m, den = 1n;
    if (x.e >= 0) num <<= BigInt(x.e); else den <<= BigInt(-x.e);
    return k >= 0 ? num < den * TEN ** BigInt(k) : num * TEN ** BigInt(-k) < den;
  };
  while (below(X)) X -= 1;
  while (!below(X + 1)) X += 1;
  return X;
}
function fixedDigits(a, p) {
  const s = scaled(exact(a), p).toString().padStart(p + 1, '0');
  return p > 0 ? s.slice(0, s.length - p) + '.' + s.slice(s.length - p) : s;
}
function expDigits(a, p) {
  if (a === 0) return { mant: p > 0 ? '0.' + '0'.repeat(p) : '0', e: 0 };
  const x = exact(a);
  let e = decade(x, a);
  let n = scaled(x, p - e);
  if (n >= TEN ** BigInt(p + 1)) { e += 1; n = scaled(x, p - e); }
  const s = n.toString();
  return { mant: p > 0 ? s[0] + '.' + s.slice(1) : s, e };
}
function expText(e) {
  return (e < 0 ? '-' : '+') + String(Math.abs(e)).padStart(2, '0');
}
function stripZeros(s) {
  const at = s.indexOf('e');
  let mant = at < 0 ? s : s.slice(0, at);
  const tail = at < 0 ? '' : s.slice(at);
  if (mant.includes('.')) mant = mant.replace(/0+$/, '').replace(/\.$/, '');
  return mant + tail;
}
export function formatReal(v, conv, prec, flags) {
  const ch = String.fromCharCode(conv);
  const c = ch.toLowerCase();
  const upper = ch !== c;
  const plus = flags & 1, space = flags & 2, alt = flags & 4;
  const neg = (v < 0) || Object.is(v, -0);
  const a = Math.abs(v);
  let body;
  if (Number.isNaN(v)) body = 'nan';
  else if (!Number.isFinite(a)) body = 'inf';
  else {
    const p = prec < 0 ? 6 : prec;
    if (c === 'f') {
      body = fixedDigits(a, p) + (alt && p === 0 ? '.' : '');
    } else if (c === 'e' || c === 'a') {
      const { mant, e } = expDigits(a, p);
      body = mant + (alt && p === 0 ? '.' : '') + 'e' + expText(e);
    } else {
      const P = p === 0 ? 1 : p;
      const X = a === 0 ? 0 : expDigits(a, P - 1).e;
      if (P > X && X >= -4) body = fixedDigits(a, P - 1 - X);
      else { const { mant, e } = expDigits(a, P - 1); body = mant + 'e' + expText(e); }
      if (alt) { if (!body.includes('.')) body = body.replace(/(e|$)/, '.$1'); }
      else body = stripZeros(body);
    }
  }
  if (upper) body = body.toUpperCase();
  const sign = (neg && !Number.isNaN(v)) ? '-' : plus ? '+' : space ? ' ' : '';
  return sign + body;
}

// ---------------------------------------------------------------------------
//  strtod: the longest prefix C would read, valued by ECMAScript's exact
//  conversion.
// ---------------------------------------------------------------------------
export function readReal(str) {
  let i = 0;
  while (i < str.length && ' \t\n\v\f\r'.includes(str[i])) i++;
  let sign = 1;
  if (str[i] === '+' || str[i] === '-') { if (str[i] === '-') sign = -1; i++; }
  const rest = str.slice(i);
  let m;
  if ((m = /^(infinity|inf)/i.exec(rest))) return { value: sign * Infinity, consumed: i + m[0].length, range: 0 };
  if ((m = /^nan(\([0-9A-Za-z_]*\))?/i.exec(rest))) return { value: NaN, consumed: i + m[0].length, range: 0 };
  if ((m = /^0[xX]([0-9a-fA-F]*)(?:\.([0-9a-fA-F]*))?(?:[pP]([+-]?\d+))?/.exec(rest)) &&
      (m[1].length + (m[2] || '').length) > 0) {
    const frac = m[2] || '';
    const mant = Number(BigInt('0x' + (m[1] || '0') + frac));
    const e = (m[3] ? parseInt(m[3], 10) : 0) - 4 * frac.length;
    const value = mant * Math.pow(2, e);
    return { value: sign * value, consumed: i + m[0].length, range: Number.isFinite(value) ? 0 : 1 };
  }
  if ((m = /^(\d+\.?\d*|\.\d+)([eE][+-]?\d+)?/.exec(rest))) {
    const value = Number(m[0]);
    const range = (!Number.isFinite(value)) || (value === 0 && /[1-9]/.test(m[1]));
    return { value: sign * value, consumed: i + m[0].length, range: range ? 1 : 0 };
  }
  return { value: 0, consumed: 0, range: 0 };
}

// ---------------------------------------------------------------------------
//  The host
// ---------------------------------------------------------------------------
export function createHost({ env = {}, write = null } = {}) {
  const host = {
    env,             // the process's environment, as genterp's getenv sees it
    instance: null,
    get memory() { return host.instance.exports.memory; },
    u8() { return new Uint8Array(host.memory.buffer); },
    readString(ptr, len = -1) {
      if (!ptr) return null;
      const u8 = host.u8();
      let end = ptr;
      if (len < 0) { while (u8[end] !== 0) end++; } else end = ptr + len;
      return dec.decode(u8.subarray(ptr, end));
    },
    writeBytes(ptr, cap, bytes) {
      const n = Math.min(bytes.length, Math.max(0, cap - 1));
      const u8 = host.u8();
      u8.set(bytes.subarray(0, n), ptr);
      if (cap > 0) u8[ptr + n] = 0;
      return bytes.length;
    },
    // a C string the module owns until free()
    alloc(str) {
      const bytes = enc.encode(str);
      const ptr = host.instance.exports.malloc(bytes.length + 1);
      const u8 = host.u8();
      u8.set(bytes, ptr);
      u8[ptr + bytes.length] = 0;
      return ptr;
    },
    free(ptr) { if (ptr) host.instance.exports.free(ptr); },
    // calls an export with string arguments, freeing them after
    withStrings(strings, fn) {
      const ptrs = strings.map((s) => host.alloc(s));
      try { return fn(...ptrs); } finally { ptrs.forEach((p) => host.free(p)); }
    },
  };
  host.imports = {
    env: {
      gt_host_format_real(value, conv, prec, flags, out, cap) {
        return host.writeBytes(out, cap, enc.encode(formatReal(value, conv, prec, flags)));
      },
      gt_host_strtod(textPtr, consumedPtr, rangePtr) {
        // read at most what a number could need
        const u8 = host.u8();
        let end = textPtr;
        while (u8[end] !== 0 && end - textPtr < 4096) end++;
        const { value, consumed, range } = readReal(dec.decode(u8.subarray(textPtr, end)));
        const dv = new DataView(host.memory.buffer);
        dv.setInt32(consumedPtr, consumed, true);
        dv.setInt32(rangePtr, range, true);
        return value;
      },
      gt_host_getenv(namePtr, out, cap) {
        const name = host.readString(namePtr);
        if (!Object.prototype.hasOwnProperty.call(host.env, name)) return -1;
        return host.writeBytes(out, cap, enc.encode(String(host.env[name])));
      },
      gt_host_write(ptr, len) {
        const text = host.readString(ptr, len);
        if (write) write(text);
      },
    },
  };
  host.attach = (instance) => { host.instance = instance; return host; };
  return host;
}
