// =============================================================================
//  genterp [platform]                                        djinterp_glue.js
//
//  The host of a genterp module built on djinterp's wasm kit
//  (GT_WASM_LIBC=djinterp), with glue.js's interface: build.sh copies it to
//  OUT/glue.js, and djinterp's js/host.mjs beside it as
//  OUT/djinterp_host.mjs, so a loader that imports createHost from the
//  glue beside the archive works whichever library is inside.
//    What it adds to djinterp's host is glue.js's own interface: u8(), its
//  name for the module's bytes; env; writeBytes, alloc, free and
//  withStrings, over the module's malloc and free; and a write(text) that
//  takes what either stream writes as text. imports, attach and readString
//  are djinterp's. Every name glue.js's host has, this one has.
//
//  path:      /platform/wasm/djinterp_glue.js
//  author(s): Samuel 'teer' Neal-Blim                     created: 2026.11.18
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
