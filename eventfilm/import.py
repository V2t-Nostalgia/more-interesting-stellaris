# SPDX-License-Identifier: MPL-2.0
"""Convert a movie and its static fallback. Python, Pillow and ffmpeg."""
from fractions import Fraction
import json
import tempfile
import argparse, io, struct, subprocess
from pathlib import Path
from PIL import Image

def window_filter(w, h, fit):
    # Account for the source display aspect ratio. Use RGB for exact odd-sized
    # padding and crop before scaling to avoid an oversized intermediate frame.
    if fit == 'cover':
        return (f"crop=w='max(1,round(min(iw,iw*{w}/{h}/dar)))':"
                f"h='max(1,round(min(ih,ih*dar*{h}/{w})))':exact=1,"
                f"scale={w}:{h}:flags=lanczos,format=rgb24")
    return (f"scale=w='max(1,round(min({w},{h}*dar)))':"
            f"h='max(1,round(min({h},{w}/dar)))':flags=lanczos,"
            f"format=rgb24,pad={w}:{h}:(ow-iw)/2:(oh-ih)/2:black")

def source_ticks(src):
    # ffmpeg subtracts the input start time from both streams.
    info = json.loads(subprocess.check_output([
        'ffprobe','-v','error','-select_streams','v:0','-show_entries',
        'format=start_time:stream=time_base:frame=best_effort_timestamp,duration,pkt_duration',
        '-of','json',str(src)]))
    scale = Fraction(info['streams'][0]['time_base'])
    origin = Fraction(info['format'].get('start_time','0'))
    frames = info['frames']
    if not frames:
        raise ValueError('missing frames')
    pts = [int(f['best_effort_timestamp']) for f in frames]
    tail = frames[-1].get('duration') or frames[-1].get('pkt_duration')
    if not tail:
        raise ValueError('missing final frame duration')
    ticks = [round((t*scale-origin)*48000) for t in pts+[pts[-1]+int(tail)]]
    if ticks[0] < 0 or any(b <= a for a,b in zip(ticks,ticks[1:])):
        raise ValueError('invalid source timestamps')
    ticks[0] = 0  # hold poster during any audio lead
    return ticks

def pack(src, out, still, w, h, *, fit=None, source_time=False):
    if not (2 <= w <= 2048 and 2 <= h <= 2048 and w*h <= 2097152):
        raise ValueError("unsupported canvas")
    cmd = ['ffmpeg','-nostdin','-v','error','-i',str(src)]
    if fit is None:
        # Preserve the original positional canvas and 450x150 poster.
        filters = (f'scale={w}:{h}:force_original_aspect_ratio=decrease:'
                   f'force_divisible_by=2:flags=lanczos,pad={w}:{h}:(ow-iw)/2:(oh-ih)/2:black,setsar=1')
    else:
        filters = window_filter(w, h, fit) + ',setsar=1'
    ticks = source_ticks(src) if source_time else None
    if not ticks:
        filters = 'fps=30:start_time=0,' + filters
    else:
        filters = filters or 'null'
    out.parent.mkdir(parents=True,exist_ok=True)
    still.parent.mkdir(parents=True,exist_ok=True)
    if out.resolve() == still.resolve() or src.resolve() in (out.resolve(), still.resolve()):
        raise ValueError('source and both outputs must be distinct')
    with tempfile.TemporaryDirectory(dir=out.parent) as tmp:
        target = Path(tmp)/'movie'
        with target.open('wb') as stream:
            poster, n = encode(cmd, filters, w, h, ticks, stream)
        if fit is None:
            poster = poster.resize((450,150),Image.Resampling.LANCZOS)
        poster.save(still,'DDS')
        target.replace(out)
    print(out,w,h,n,out.stat().st_size)

def encode(cmd, filters, w, h, ticks, stream):
    lengths = []
    stream.seek(24+12*(len(ticks)-1) if ticks else 16)
    n = 0
    with subprocess.Popen(cmd+['-map','0:v:0','-vf',filters,'-fps_mode','passthrough',
                               '-pix_fmt','rgb24','-f','rawvideo','-'],stdout=subprocess.PIPE) as proc:
        try:
            while raw := proc.stdout.read(w*h*3):
                frame = Image.frombytes('RGB',(w,h),raw)
                if not n:
                    poster = frame.convert('RGBA')
                buf = io.BytesIO()
                frame.save(buf,'JPEG',quality=88)
                if ticks:
                    lengths.append(buf.tell())
                else:
                    stream.write(struct.pack('<I',buf.tell()))
                stream.write(buf.getbuffer())
                n += 1
        except BaseException:
            proc.kill()
            raise
    if proc.returncode or not n:
        raise ValueError('invalid video')
    if ticks and len(ticks)!=n+1:
        raise ValueError('timestamp/frame mismatch')
    samples = ticks[-1] if ticks else n*1600
    stream.flush()
    offset = stream.tell()
    subprocess.run(cmd+['-map','0:a:0','-af',
        f'aresample=48000:async=1:first_pts=0,apad,atrim=end_sample={samples}',
        '-ac','2','-f','s16le','-'],stdout=stream,check=True)
    if stream.tell()-offset!=4*samples:
        raise ValueError('missing audio')
    header = struct.pack('<4sIII',b'MJF2' if ticks else b'MJF1',w,h,n)
    if ticks:
        header += struct.pack(f'<{n+1}Q{n}I',*ticks,*lengths)
    stream.seek(0)
    stream.write(header)
    return poster, n

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    for name in ('source','movie','poster'):
        p.add_argument(name,type=Path)
    p.add_argument('width', type=int, nargs='?', help='legacy movie width')
    p.add_argument('height', type=int, nargs='?', help='legacy movie height')
    p.add_argument('--window', type=int, nargs=2, metavar=('W', 'H'),
                   help='use the picture slot dimensions for both movie and DDS')
    p.add_argument('--fit', choices=('contain', 'cover'),
                   help='with --window: pad to show all (default) or center crop')
    p.add_argument('--source-time', action='store_true', help='preserve source timestamps (MJF2, requires ffprobe)')
    a=p.parse_args()
    if a.window:
        if a.width is not None or a.height is not None:
            p.error('choose either --window W H or legacy width height')
        pack(a.source, a.movie, a.poster, *a.window, fit=a.fit or 'contain', source_time=a.source_time)
    else:
        if a.fit or a.width is None or a.height is None:
            p.error('use --window W H [--fit contain|cover] or legacy width height')
        pack(a.source, a.movie, a.poster, a.width, a.height, source_time=a.source_time)
