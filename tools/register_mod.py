# SPDX-License-Identifier: MPL-2.0
"""Register a reviewed unpacked Mod in a trusted delivery profile before launch."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import stat
import tempfile


def require(ok, reason):
    if not ok:
        raise ValueError(reason)


def checked(path, directory):
    info = path.lstat()
    require(not (getattr(info, 'st_file_attributes', 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT)
            and (stat.S_ISDIR if directory else stat.S_ISREG)(info.st_mode), path)
    return info


def inventory(root):
    checked(root, True)
    name = root.name
    require(re.fullmatch(r'[A-Za-z0-9_-]{1,128}', name)
            and not re.fullmatch(r'CON|PRN|AUX|NUL|COM[0-9]|LPT[0-9]', name, re.I), name)
    files = {}
    pending = [root]
    while pending:
        for item in pending.pop().iterdir():
            attrs = item.lstat()
            if stat.S_ISDIR(attrs.st_mode):
                checked(item, True)
                pending.append(item)
                continue
            size = checked(item, False).st_size
            key = item.relative_to(root).as_posix()
            film = key.startswith('mis/event_videos/') and key.endswith('.mjf')
            require(size > 0 and (film or size <= 16 << 20) and len(files) < 4096, item)
            digest = hashlib.sha256()
            with item.open('rb') as src:
                for chunk in iter(lambda: src.read(65536), b''):
                    digest.update(chunk)
                require(src.tell() == size, item)
            files[key] = digest.hexdigest()
    require('descriptor.mod' in files, 'missing descriptor.mod')
    return dict(format=1, folder=name, files=dict(sorted(files.items())))


def register(profile, root, output):
    require(checked(profile, False).st_size <= 1 << 20, profile)
    require(not output.resolve().is_relative_to(root.resolve()), 'output inside Mod')
    doc = json.loads(profile.read_bytes())
    require(doc['format'] == 1 and re.fullmatch('[0-9a-f]{64}', doc['sha256'])
            and isinstance(doc['entries'], dict), 'invalid base profile')
    doc['mod_resources'] = inventory(root)
    payload = (json.dumps(doc, ensure_ascii=False, indent=2) + '\n').encode()
    require(len(payload) <= 1 << 20, 'profile too large')
    if output.exists():
        checked(output, False)
    with tempfile.NamedTemporaryFile(dir=output.parent, delete=False) as f:
        tmp = Path(f.name)
        try:
            f.write(payload)
            f.close()
            os.replace(tmp, output)
        finally:
            tmp.unlink(missing_ok=True)
    return doc['mod_resources']


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    for arg in ('profile', 'mod', 'output'):
        cli.add_argument(arg, type=Path)
    args = cli.parse_args()
    result = register(args.profile, args.mod, args.output)
    print(result['folder'], len(result['files']), args.output)
