# SPDX-License-Identifier: MIT
"""Assemble or verify the offline MIS player package. See docs/PACKAGE.md."""
import argparse
import os
from pathlib import Path
import stat
import sys
import tempfile
import zipfile

sys.dont_write_bytecode = True
import package

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / 'out'
RELEASE = OUT / 'release'
STATUS = b'MIS Alpha - local build, not officially released.\n'


def components(name):
    return [package.leaf(part, name) for part in name.split('/')]


def repo_path(name):
    path = ROOT
    for part in components(name):
        path /= part
        info = path.lstat()
        if (stat.S_ISLNK(info.st_mode) or
                getattr(info, 'st_file_attributes', 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT):
            raise ValueError(f'{name}: link or reparse point')
    return path


def inputs():
    for tree in ('parts', 'root'):
        for rel, path in package.files(repo_path('distribution/' + tree)):
            yield tree + '/' + rel, path
    manifest = package.declaration(repo_path('distribution/files.json'))
    for name, source in manifest['imports'].items():
        path = repo_path(source)
        if not path.is_file():
            raise ValueError(f'{source}: expected a regular file')
        yield name, path


def stage(folder):
    seen = {}
    for name, source in inputs():
        package.claim(seen, name.casefold(), source)
        dest = folder.joinpath(*components(name))
        dest.parent.mkdir(parents=True, exist_ok=True)
        dest.write_bytes(source.read_bytes())


def verify(source, release):
    payload, listing, deploy, anchor = package.collect(source)
    with zipfile.ZipFile(release / 'Player.zip') as archive:
        if archive.namelist() != sorted(payload):
            raise ValueError('Player.zip: unexpected or missing entries')
        for name, data in payload.items():
            if archive.read(name) != data:
                raise ValueError(f'Player.zip: content mismatch in {name}')
    files = {'Player.zip': package.digest((release / 'Player.zip').read_bytes())}
    for name, value in [('sources.json', listing), ('deployment.json', deploy),
                        ('anchor.json', anchor)]:
        data = (release / name).read_bytes()
        if data != package.encode(value):
            raise ValueError(f'{name}: manifest mismatch')
        files[name] = package.digest(data)
    sums = ''.join(f'{files[k]}  {k}\n' for k in sorted(files, key=str.casefold))
    if (release / 'SHA256SUMS').read_bytes() != sums.encode():
        raise ValueError('SHA256SUMS mismatch')
    if (release / 'NOT-READY').read_bytes() != STATUS:
        raise ValueError('Unexpected release status')
    print(f'Verified {len(payload)} archive entries and {len(deploy)} installed files.')


def run(check):
    OUT.mkdir(exist_ok=True)
    repo_path('out')
    if RELEASE.exists():
        repo_path('out/release')
    if (RELEASE / 'READY').exists():
        raise ValueError('Use a separate output directory for local builds')
    with tempfile.TemporaryDirectory(dir=OUT) as temp:
        source = Path(temp) / 'inputs'
        stage(source)
        if check:
            verify(source, RELEASE)
            return
        target = Path(temp) / 'release'
        package.build(source, target)
        (target / 'NOT-READY').write_bytes(STATUS)
        verify(source, target)
        RELEASE.mkdir(exist_ok=True)
        for path in sorted(target.iterdir(), key=lambda p: p.name == 'SHA256SUMS'):
            os.replace(path, RELEASE / path.name)


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--check', action='store_true',
                        help='verify the existing package against current inputs')
    try:
        run(parser.parse_args().check)
    except (OSError, ValueError, KeyError, zipfile.BadZipFile) as error:
        parser.error(str(error))
