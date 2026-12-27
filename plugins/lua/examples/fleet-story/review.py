# SPDX-License-Identifier: MIT
"""Check a story submission. Only an assembler can write to the trusted destination."""
import argparse
import hashlib
import json
from pathlib import Path
import stat
import tempfile

from story import submission, write_files


def check_item(path, kind):
    info = path.lstat()
    if (not kind(info.st_mode) or getattr(info, "st_file_attributes", 0)
            & stat.FILE_ATTRIBUTE_REPARSE_POINT):
        raise ValueError(f"unexpected file type: {path}")
    if kind == stat.S_ISREG and info.st_size > 65536:
        raise ValueError(f"oversize file: {path}")


def inspect(root):
    check_item(root, stat.S_ISDIR)
    sources = list(root.glob("*.lua"))
    if len(sources) != 1:
        raise ValueError("expected one story source")
    source = sources[0]
    check_item(source, stat.S_ISREG)
    files = submission(source)
    dirs = {p.as_posix() for key in files for p in Path(key).parents}
    pending = [root]
    seen = set()
    while pending:
        for item in pending.pop().iterdir():
            key = item.relative_to(root).as_posix()
            if key in dirs:
                check_item(item, stat.S_ISDIR)
                pending.append(item)
            elif key in files:
                check_item(item, stat.S_ISREG)
                if item.read_bytes() != files[key].encode():
                    raise ValueError(f"changed file: {key}")
                seen.add(key)
            else:
                raise ValueError(f"unexpected path: {key}")
    if seen != set(files):
        raise ValueError(f"missing files: {sorted(set(files) - seen)}")
    digest = hashlib.sha256(json.dumps(files, sort_keys=True).encode()).hexdigest()
    return source.stem, files, digest


def approve(root, dest, name, files):
    if dest.resolve().is_relative_to(root.resolve()):
        raise ValueError("keep approvals outside the submission")
    dest.mkdir(parents=True, exist_ok=True)
    package = dest / name
    rule = dest / (name + ".json")
    if package.exists() or rule.exists():
        raise FileExistsError("use a new review destination for revisions")
    with tempfile.TemporaryDirectory(dir=dest) as tmp:
        snapshot = Path(tmp) / name
        write_files(snapshot, {k.split("/", 1)[1]: v for k, v in files.items()
                               if k.startswith(name + "/")})
        snapshot.rename(package)
    write_files(dest, {rule.name: files["pending.json"]})


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("submission", type=Path)
    parser.add_argument("--approve", metavar="REVIEWED_SHA256")
    parser.add_argument("--to", type=Path)
    args = parser.parse_args()
    if (args.approve is None) != (args.to is None):
        parser.error("use --approve and --to together")
    name, files, digest = inspect(args.submission)
    print(files["pending.json"])
    print("Review SHA256", digest)
    if args.approve is not None:
        if args.approve != digest:
            parser.error("review digest mismatch")
        approve(args.submission, args.to, name, files)
        print("Approved snapshot:", args.to / name)
