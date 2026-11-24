"""Dry-runs genterp's layout map (docs/stems/layout_map.tsv) over the tree:
every file under inc/, src/, tests/ and tools/ placed by exactly one line or
left where it is; no two files landing on one path; every new folder in the
shape (<root>/genterp/modules/<component>[/<nested>]/<facet>/..., or
<root>/genterp/tools/<tool>/<facet>/...). Prints the tree it would make,
and what does not move.

    python3 -I tools/layout_check.py [ROOT]
"""

import os
import re
import sys

ROOT = sys.argv[1] if len(sys.argv) > 1 else "."
FACETS = ("c", "cpp", "env", "config")
SHAPE = re.compile(r"^(inc|src|tests)/genterp/(?:"
                   r"modules/[a-z0-9_]+(?:/[a-z0-9_]+){0,3}/(?:c|cpp|env|"
                   r"config)(?:/.*)?"
                   r"|tools/[a-z0-9_]+/(?:c|cpp|env|config)(?:/.*)?"
                   r"|genterp\.h(?:pp)?|genterp_tests\.c|wasm/.*)$")


def read_map():
    folders, files = {}, {}
    with open(os.path.join(ROOT, "docs/stems/layout_map.tsv"),
              encoding="utf-8") as f:
        for n, line in enumerate(f, 1):
            line = line.rstrip("\n")
            if not line or line.startswith("#"):
                continue
            parts = line.split("\t")
            old, new = parts[0], parts[1]
            if os.path.isdir(os.path.join(ROOT, old)):
                assert old not in folders, f"line {n}: {old} twice"
                folders[old] = new
            elif os.path.isfile(os.path.join(ROOT, old)):
                assert old not in files, f"line {n}: {old} twice"
                files[old] = new
            else:
                raise SystemExit(f"line {n}: {old} is not in the tree")
    return folders, files


def main():
    folders, files = read_map()
    placed, stays, bad = {}, [], []
    for top in ("inc", "src", "tests", "tools"):
        for dirpath, _, names in os.walk(os.path.join(ROOT, top)):
            rel_dir = os.path.relpath(dirpath, ROOT)
            for name in sorted(names):
                old = os.path.join(rel_dir, name)
                if old in files:
                    new = files[old]
                elif rel_dir in folders:
                    new = os.path.join(folders[rel_dir], name)
                else:
                    stays.append(old)
                    continue
                if new in placed:
                    bad.append(f"{old} and {placed[new]} both go to {new}")
                placed[new] = old
                if not SHAPE.match(new):
                    bad.append(f"{new} is not in the shape")
    by_folder = {}
    for new in placed:
        by_folder.setdefault(os.path.dirname(new), []).append(
            os.path.basename(new))
    for folder in sorted(by_folder):
        print(f"{folder}/  ({len(by_folder[folder])})")
    print(f"\n{len(placed)} files move; {len(stays)} stay where they are:")
    for old in stays:
        print("  " + old)
    if bad:
        print("\nPROBLEMS:")
        for b in bad:
            print("  " + b)
        sys.exit(1)
    print("\nevery moved file has one place, in the shape")


main()
