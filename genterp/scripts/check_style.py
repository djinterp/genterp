#!/usr/bin/env python3
# =============================================================================
#  genterp [scripts]                                            check_style.py
#
#  The mechanical half of djinterp's style guides, for genterp's tree:
#  banner geometry, include guards derived from the path, no tabs, no
#  trailing space, one final newline, and lines over 80 characters
#  reported. With --fix it rewrites what it can (banner spacing, guards,
#  whitespace) and reports the rest.
#
#      python3 scripts/check_style.py [--fix] [--root=DIR --project=NAME]
#                                     [paths]
#
#  --root and --project check another tree by the same rules: hexcourse's
#  app is checked with --root=../app --project=hexcourse.
#
#  path:      /scripts/check_style.py
#  author(s): Samuel 'teer' Neal-Blim                     created: 2026.11.10
# =============================================================================
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
PROJECT = 'genterp'
WIDTH = 80
EXTS = {'.h', '.c', '.hpp', '.cpp'}
SUBSYSTEM = {'c': 'C_', 'config': 'CONFIG_', 'platform': 'PLATFORM_',
             'tools': 'TOOLS_', 'tests': 'TEST_'}


def guard_for(path):
    """PROJECT_ + subsystem + directories + stem + _H, merged as djinterp."""
    rel = path.relative_to(ROOT)
    parts = list(rel.parts)
    if parts[:2] == ['inc', PROJECT]:
        parts = parts[2:]
    words = []
    for i, p in enumerate(parts):
        stem = p.rsplit('.', 1)[0] if i == len(parts) - 1 else p
        words.append(stem)
    text = PROJECT.upper() + '_' + '_'.join(words) + ('_HPP' if path.suffix == '.hpp' else '_H')
    text = re.sub(r'[^A-Za-z0-9]+', '_', text).upper()
    # merge a run of words that repeats the run before it
    toks = text.split('_')
    changed = True
    while changed:
        changed = False
        for n in range(len(toks) // 2, 0, -1):
            for i in range(0, len(toks) - 2 * n + 1):
                if toks[i:i + n] == toks[i + n:i + 2 * n]:
                    toks = toks[:i + n] + toks[i + 2 * n:]
                    changed = True
                    break
            if changed:
                break
    return '_'.join(toks)


def fix_banner(lines, path):
    msgs = []
    if not lines or not lines[0].startswith('/****'):
        return lines, ['no banner']
    if lines[0] != '/' + '*' * 79:
        lines[0] = '/' + '*' * 79
        msgs.append('banner: opening rule')
    m = re.match(r'^\* (\S+ \[[a-z_]+\])\s+(\S+)$', lines[1])
    if m:
        tag, name = m.group(1), m.group(2)
        if name != path.name:
            msgs.append(f'banner: title names {name}, file is {path.name}')
            name = path.name
        want = '* ' + tag + ' ' * max(1, WIDTH - 2 - len(tag) - len(name)) + name
        if lines[1] != want:
            lines[1] = want
            msgs.append('banner: title line')
    for i, line in enumerate(lines[:40]):
        m = re.match(r"^\* author\(s\): (.+?)\s+created: (\S+)$", line)
        if m:
            left = f'* author(s): {m.group(1)}'
            right = f'created: {m.group(2)}'
            want = left + ' ' * max(1, WIDTH - len(left) - len(right)) + right
            if line != want:
                lines[i] = want
                msgs.append('banner: author line')
            if i + 1 < len(lines):
                m2 = re.match(r'^\*\s+revised: (\S+)$', lines[i + 1])
                if m2:
                    right = f'revised: {m2.group(1)}'
                    want = '*' + ' ' * (WIDTH - 1 - len(right)) + right
                    if lines[i + 1] != want:
                        lines[i + 1] = want
                        msgs.append('banner: revised line')
        if line.startswith('*****') and line.endswith('/') and i > 1:
            if line != '*' * 79 + '/':
                lines[i] = '*' * 79 + '/'
                msgs.append('banner: closing rule')
            break
    return lines, msgs


def fix_guard(lines, path):
    if path.suffix not in ('.h', '.hpp'):
        return lines, []
    want = guard_for(path)
    msgs = []
    for i, line in enumerate(lines):
        m = re.match(r'^#ifndef (\w+_H(PP)?)$', line)
        if m and i + 1 < len(lines) and lines[i + 1].startswith('#define ' + m.group(1)):
            have = m.group(1)
            if have != want:
                msgs.append(f'guard: {have} -> {want}')
                lines = [l.replace(have, want) for l in lines]
            if not re.match(r'^#define \w+ 1$', lines[i + 1]):
                msgs.append('guard: #define without the value 1')
            break
    else:
        msgs.append('guard: none found')
    return lines, msgs


def check(path, fix):
    text = path.read_text(encoding='utf-8')
    msgs = []
    if '\t' in text:
        msgs.append('tab characters')
        if fix:
            text = text.replace('\t', '    ')
    lines = text.split('\n')
    if lines and lines[-1] == '':
        lines = lines[:-1]
    stripped = [l.rstrip() for l in lines]
    if stripped != lines:
        msgs.append('trailing whitespace')
        lines = stripped
    lines, m1 = fix_banner(lines, path)
    lines, m2 = fix_guard(lines, path)
    msgs += m1 + m2
    long_lines = [i + 1 for i, l in enumerate(lines) if len(l) > WIDTH]
    out = '\n'.join(lines) + '\n'
    if fix and out != path.read_text(encoding='utf-8'):
        path.write_text(out, encoding='utf-8')
    return msgs, long_lines


def main(argv):
    global ROOT, PROJECT
    fix = '--fix' in argv
    for a in argv:
        if a.startswith('--root='):
            ROOT = Path(a[len('--root='):]).resolve()
        elif a.startswith('--project='):
            PROJECT = a[len('--project='):]
    args = [a for a in argv if not a.startswith('--')]
    paths = [Path(a).resolve() for a in args] or [ROOT / 'inc', ROOT / 'src', ROOT / 'tests', ROOT / 'platform']
    files = []
    for p in paths:
        files += [p] if p.is_file() else sorted(q for q in p.rglob('*') if q.suffix in EXTS)
    bad = 0
    for f in files:
        msgs, long_lines = check(f, fix)
        rel = f.relative_to(ROOT)
        for m in msgs:
            print(f'{rel}: {m}' + (' (fixed)' if fix and not m.startswith(('no banner', 'guard: none', 'banner: title names')) else ''))
        if long_lines:
            print(f'{rel}: {len(long_lines)} line(s) over {WIDTH}: {long_lines[:8]}')
        bad += bool(msgs) or bool(long_lines)
    print(f'checked {len(files)} file(s); {bad} with notes')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv[1:]))
