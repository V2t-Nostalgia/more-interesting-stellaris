# SPDX-License-Identifier: MIT
"""Build a cold installation from independent, already populated package trees."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import stat
import tempfile
import zipfile

INDEX = 'game/mis/plugins.json'
SERVICES = 'game/mis/services/plugins.json'


def digest(data):
    return hashlib.sha256(data).hexdigest()


def encode(value):
    return (json.dumps(value, ensure_ascii=False, indent=2) + '\n').encode()


def leaf(name, where):
    if not isinstance(name, str) or not name or name.endswith((' ', '.')) or (
        re.search(r'[<>:"/\\|?*\x00-\x1f]', name) or
        re.fullmatch(r'CON|PRN|AUX|NUL|CONIN\$|CONOUT\$|(?:LPT|COM)[0-9¹²³]',
                     name.split('.')[0].rstrip(), re.I)
    ):
        raise ValueError(f'{where}: unsafe Windows name {name!r}')
    return name


def files(root):
    """Inspect before descending. Do not follow junctions, links or device files."""
    stack = [root]
    while stack:
        path = stack.pop()
        info = path.lstat()
        if stat.S_ISLNK(info.st_mode) or getattr(info, 'st_file_attributes', 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT:
            raise ValueError(f'{path}: link or reparse point in input')
        if path != root:
            leaf(path.name, path)
        if stat.S_ISDIR(info.st_mode):
            stack.extend(sorted(path.iterdir(), key=lambda p: p.name, reverse=True))
        elif stat.S_ISREG(info.st_mode):
            yield path.relative_to(root).as_posix(), path
        else:
            raise ValueError(f'{path}: not a regular file')


def claim(table, key, origin):
    if key in table:
        target = ' '.join(key) if isinstance(key, tuple) else repr(key)
        raise ValueError(f'{origin}: conflict on {target} with {table[key]}')
    table[key] = origin


def declaration(path):
    def unique(pairs):
        obj = {}
        for key, value in pairs:
            if key in obj:
                raise ValueError(f'duplicate field {key!r}')
            obj[key] = value
        return obj
    try:
        return json.loads(path.read_bytes().decode('utf-8-sig'), object_pairs_hook=unique)
    except ValueError as error:
        raise ValueError(f'{path}: cannot read declaration: {error}') from error


def collect(source):
    payload, names, dirs, installed, archive = {}, {}, {}, {}, {}
    origins, instructions, fragments, services = {}, [], [], []
    def add(name, data, sources, dest=None):
        label = ', '.join(sources)
        # Check both extraction paths and the paths after installation.
        for space, key in [('zip', name), ('install', dest)]:
            if not key:
                continue
            parts = key.casefold().split('/')
            for i in range(1, len(parts)):
                prefix = (space, '/'.join(parts[:i]))
                if prefix in names:
                    raise ValueError(f'{label}: directory conflicts with file {names[prefix]}')
                dirs[prefix] = label
            k = (space, key.casefold())
            if k in dirs:
                raise ValueError(f'{label}: file conflicts with directory from {dirs[k]}')
            claim(names, k, label)
        if dest:
            installed[dest] = data
            archive[dest] = name
        payload[name] = data
        origins[name] = sources

    for rel, path in files(source):
        kind, _, tail = rel.partition('/')
        if kind == 'root' and tail:
            add(tail, path.read_bytes(), [rel])
            continue
        owner, _, key = tail.partition('/')
        if kind != 'parts' or not key:
            raise ValueError(f'{path}: expected root/ or parts/<folder>/')
        if key == 'README.txt':
            instructions.append((rel, path.read_text('utf-8-sig').strip()))
        elif key.startswith('game/mis/plugins/') and key.lower().endswith('.dll.json'):
            row = declaration(path)
            if not isinstance(row, dict):
                raise ValueError(f'{path}: expected provider object')
            fragments.append((owner, rel, {'providers': [dict(row, plugin=path.stem)]}))
        elif key in (INDEX, 'provider.json', SERVICES):
            value = declaration(path)
            if key == SERVICES:
                services.append((owner, rel, value))
            else:
                if key == 'provider.json':
                    value = {'providers': value if isinstance(value, list) else [value]}
                fragments.append((owner, rel, value))
        elif key.startswith(('game/', 'documents/')):
            add(tail, path.read_bytes(), [rel], key)
        else:
            raise ValueError(f'{path}: not an install tree or declaration')

    if instructions:
        name = 'README.txt'
        start = payload.get(name, b'').decode('utf-8-sig').strip()
        text = '\n\n'.join(filter(None, [start, *(t for _, t in instructions)])) + '\n'
        sources = [r for r, _ in instructions]
        if name in payload:
            payload[name] = text.encode('utf-8-sig')
            origins[name].extend(sources)
        else:
            add(name, text.encode('utf-8-sig'), sources)

    def index(owner, key, value, refs):
        add(owner + '/' + key, encode(value), list(dict.fromkeys(refs)), key)

    def image(folder, name, refs, rel):
        key = folder + leaf(name, rel)
        if key not in installed:
            raise ValueError(f'{rel}: missing declared image {key}')
        refs.extend(origins[archive[key]])
        return digest(installed[key])

    refs, providers, caps, plugins = [], [], {}, {}
    host, core, platform = None, None, None
    for owner, rel, fragment in fragments:
        refs.append(rel)
        try:
            if 'platform' in fragment:
                if host:
                    raise ValueError(f'conflicting platform with {host}/{INDEX}')
                host = owner
                platform = dict(fragment['platform'])
                platform['sha'] = image('game/mis/', platform['file'], refs, rel)
                if 'core' in fragment:
                    core = image('game/', fragment['core'], refs, rel)
            for entry in fragment.get('providers', []):
                row = dict(entry)
                name = leaf(row['plugin'], rel)
                claim(caps, row['capability'], rel)
                claim(plugins, name.casefold(), rel)
                row['dll'] = image('game/mis/plugins/', name, refs, rel)
                row.pop('words', None)
                if 'game/mis/plugins/' + name + '.words' in installed:
                    row['words'] = image('game/mis/plugins/', name + '.words', refs, rel)
                providers.append(row)
        except (KeyError, ValueError, TypeError, AttributeError) as e:
            if str(e).startswith(rel + ':'):
                raise
            raise ValueError(f'{rel}: cannot merge plugin declaration: {e}') from e
    if not host:
        raise ValueError(f'{source}: missing platform declaration in {INDEX}')
    index(host, INDEX, dict(platform=platform, providers=providers), refs)

    if services:
        rows, seen, refs = {}, {}, []
        for owner, rel, data in services:
            refs.append(rel)
            try:
                for key, value in data.items():
                    claim(seen, key, rel)
                    row = dict(value)
                    row['sha'] = image('game/mis/services/', row['file'], refs, rel)
                    rows[key] = row
            except (KeyError, ValueError, TypeError, AttributeError) as e:
                raise ValueError(f'{rel}: cannot merge service declaration: {e}') from e
        # Split services share the engine's single service catalogue.
        owners = {owner for owner, _, _ in services}
        index(owners.pop() if len(owners) == 1 else host, SERVICES, rows, refs)

    listing = {k: dict(source=origins[k], size=len(v), sha256=digest(v))
               for k,v in sorted(payload.items())}
    deployment = {k: digest(v) for k,v in sorted(installed.items())}
    anchor = {}
    if core:
        native = sorted([platform['sha'], *(p['dll'] for p in providers)])
        material = 'core ' + core + '\n' + ''.join('native ' + n + '\n' for n in native)
        anchor = dict(core=core, native=native, all_loaded_no_script='# ' + digest(material.encode()))
    return payload, listing, deployment, anchor


def build(source, out):
    if out.resolve().is_relative_to(source.resolve()):
        raise ValueError(f'{out}: output inside input {source}')
    payload, listing, deploy, anchor = collect(source)
    out.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory(dir=out) as tmp:
        target = Path(tmp)
        with zipfile.ZipFile(target/'Player.zip', 'w') as z:
            for key, data in sorted(payload.items()):
                z.writestr(zipfile.ZipInfo(key), data, zipfile.ZIP_DEFLATED)
        for name, data in [('sources', listing), ('deployment', deploy), ('anchor', anchor)]:
            (target/(name+'.json')).write_bytes(encode(data))
        sums = ''.join(digest(p.read_bytes())+'  '+p.name+'\n' for p in sorted(target.iterdir(), key=lambda p: p.name.casefold()))
        (target/'SHA256SUMS').write_bytes(sums.encode())
        for item in sorted(target.iterdir(), key=lambda p:p.name=='SHA256SUMS'):
            os.replace(item, out/item.name)
    print(sums, end='')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    try:
        build(args.source, args.output)
    except (OSError, ValueError) as error:
        parser.error(str(error))
