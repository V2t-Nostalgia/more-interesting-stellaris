# SPDX-License-Identifier: MPL-2.0
"""Inspect eventfilm output without loading the whole movie."""
import argparse, hashlib, io, json, struct
from pathlib import Path
from PIL import Image


def inspect_movie(path):
    size = path.stat().st_size
    with path.open('rb') as f:
        def read(n):
            if n > size - f.tell():
                raise ValueError('truncated movie')
            data = f.read(n)
            if len(data) != n:
                raise ValueError('short read')
            return data
        magic, w, h, count = struct.unpack('<4sIII', read(16))
        if magic not in (b'MJF1', b'MJF2') or not count or count > size // 4:
            raise ValueError('bad movie header')
        if magic == b'MJF2':
            times = [v for v, in struct.iter_unpack('<Q', read(8*(count+1)))]
            if times[0] or any(x >= y for x,y in zip(times,times[1:])):
                raise ValueError('invalid sample boundaries')
            samples = times[-1]
            lengths = struct.iter_unpack('<I', read(count*4))
        else:
            samples = count*1600
            lengths = (struct.unpack('<I', read(4)) for _ in range(count))
        different = 0
        previous = None
        for i, (length,) in enumerate(lengths):
            if not length or length > size - f.tell() - 4*samples:
                raise ValueError('invalid JPEG length')
            frame = read(length)
            if i in (0,count//2,count-1):
                with Image.open(io.BytesIO(frame)) as im:
                    if im.format != 'JPEG' or im.size != (w,h):
                        raise ValueError('invalid frame dimensions')
                    im.load()
            digest = hashlib.sha256(frame).digest()
            different += digest != previous
            previous = digest
        offset = f.tell()
        if size != offset + 4*samples:
            raise ValueError('wrong PCM extent')
        return dict(movie=str(path), format=magic.decode(), width=w, height=h,
                    frames=count, seconds=samples/48000, mean_fps=count*48000/samples,
                    jpeg_runs=different, pcm_offset=offset, bytes=size)


if __name__ == '__main__':
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('movies', type=Path, nargs='+')
    for path in p.parse_args().movies:
        print(json.dumps(inspect_movie(path)))
