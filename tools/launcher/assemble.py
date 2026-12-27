# SPDX-License-Identifier: MPL-2.0
"""Assemble an approved, relative file map into a new package. No source discovery."""
from pathlib import Path, PureWindowsPath
from seal import sha, seal
import json, shutil, sys, re, os

def reserved(part):
    if hasattr(os.path, 'isreserved'):
        return os.path.isreserved(part)
    return PureWindowsPath(part).is_reserved()

def relative(key):
    path = PureWindowsPath(key)
    if (not key or path.anchor or key != path.as_posix() or ':' in key or
        any(p in ('', '.', '..') or p.endswith(('.', ' ')) or
            reserved(p) for p in key.split('/'))):
        raise ValueError(key)
    return Path(*path.parts)

def assemble(template, review_file, sources_file, target):
    review = json.loads(review_file.read_bytes())
    files = review['payload']
    sources = json.loads(sources_file.read_bytes())
    if files.keys() != sources.keys():
        raise ValueError('Approved file map differs from assembly')
    if len({k.casefold() for k in files}) != len(files):
        raise ValueError('Duplicate destination')
    for key in (*review['root'], *review['assets']):
        if relative(key).name != key:
            raise ValueError(key)
    for key, expected in files.items():
        relative(key)
        src = sources_file.parent / sources[key]
        if not re.fullmatch('[a-f0-9]{64}', expected) or sha(src) != expected:
            raise ValueError('Source differs from review: ' + key)
    target.mkdir()
    for key, source in sources.items():
        dest = target / 'data' / relative(key)
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(sources_file.parent / source, dest)
    return seal(template, target, review)

if __name__ == '__main__':
    print(assemble(*map(Path, sys.argv[1:])))
