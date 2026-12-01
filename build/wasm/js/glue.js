// =============================================================================
//  genterp [wasm]                                                     glue.js
//
//  The host of a genterp module: djinterp's wasm module's host
//  (DJINTERP_ROOT/build/wasm/js/host.mjs), with glue.js's interface.
//  build/wasm/build.sh copies it to OUT/glue.js, and djinterp's host beside
//  it as OUT/djinterp_host.mjs, so a loader imports createHost from the
//  glue beside the archive.
//    What it adds to djinterp's host is glue.js's own interface: u8(), its
//  name for the module's bytes; env; writeBytes, alloc, free and
//  withStrings, over the module's malloc and free; and a write(text) that
//  takes what either stream writes as text. imports, attach and readString
//  are djinterp's.
//
//  path:      /build/wasm/js/glue.js
//  author(s): Samuel 'teer' Neal-Blim                     created: 2026.11.18
//                                                         revised: 2026.11.30
// =============================================================================

import { createHost as djinterpHost } from './djinterp_host.mjs';

export { formatReal, readReal } from './djinterp_host.mjs';

const encoder = new TextEncoder();
const decoder = new TextDecoder();

// createHost
//   djinterp's host, under glue.js's names. `write(text)`, when given, has
// both streams' bytes as text; without it djinterp's default writes them
// to the console.
export function createHost({ env = {}, write = null, ...rest } = {}) {
  const host = djinterpHost({
    ...rest,
    env,
    write: write
      ? (stream, bytes) => {
          write(decoder.decode(bytes));
          return bytes.length;
        }
      : null,
  });

  host.env = env;
  host.u8 = () => host.bytes();

  // at most cap - 1 bytes and a NUL into the module; the whole length back
  host.writeBytes = (ptr, cap, bytes) => host.copyOut(ptr, cap, bytes);

  // a C string the module owns until free()
  host.alloc = (str) => {
    const bytes = encoder.encode(str);
    const ptr = host.instance.exports.malloc(bytes.length + 1);
    const u8 = host.u8();

    u8.set(bytes, ptr);
    u8[ptr + bytes.length] = 0;

    return ptr;
  };

  host.free = (ptr) => { if (ptr) host.instance.exports.free(ptr); };

  // calls an export with string arguments, freeing them after
  host.withStrings = (strings, fn) => {
    const ptrs = strings.map((s) => host.alloc(s));

    try { return fn(...ptrs); } finally { ptrs.forEach((p) => host.free(p)); }
  };

  return host;
}
