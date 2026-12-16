#!/usr/bin/env python3
"""Shared is the single source of truth; sketch-local copies are generated."""
import argparse, json, pathlib
root=pathlib.Path(__file__).resolve().parents[1]
p=argparse.ArgumentParser();p.add_argument('--check',action='store_true');a=p.parse_args()
files=json.loads((root/'Shared/targets.json').read_text());bad=[]
for name,targets in files.items():
    src=(root/'Shared'/name).read_bytes()
    for folder in targets:
        dst=root/folder/name
        if not dst.exists() or dst.read_bytes()!=src:
            if a.check: bad.append(str(dst.relative_to(root)))
            else: dst.write_bytes(src)
if bad: raise SystemExit('Shared copies out of sync: '+', '.join(bad))
print('Shared headers '+('verified' if a.check else 'synchronized'))
