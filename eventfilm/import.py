# SPDX-License-Identifier: MPL-2.0
"""Convert a short movie and its static fallback. Python, Pillow and ffmpeg."""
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

def pack(src, out, still, w, h, *, fit=None):
    if not (2 <= w <= 2048 and 2 <= h <= 2048 and w*h <= 2097152):
        raise ValueError("unsupported canvas")
    cmd = ['ffmpeg','-nostdin','-v','error','-i',str(src)]
    if fit is None:
        # Preserve the original positional canvas and 450x150 poster.
        filters = (f'fps=30:start_time=0,scale={w}:{h}:force_original_aspect_ratio=decrease:'
                   f'force_divisible_by=2:flags=lanczos,pad={w}:{h}:(ow-iw)/2:(oh-ih)/2:black,setsar=1')
    else:
        filters = 'fps=30:start_time=0,' + window_filter(w, h, fit) + ',setsar=1'
    data = bytearray()
    n = 0
    with subprocess.Popen(cmd+['-map','0:v:0','-vf',filters,'-frames:v','901',
                               '-pix_fmt','rgb24','-f','rawvideo','-'],stdout=subprocess.PIPE) as proc:
        try:
            while raw := proc.stdout.read(w*h*3):
                frame = Image.frombytes('RGB',(w,h),raw)
                if not n:
                    poster = frame.convert('RGBA')
                buf = io.BytesIO()
                frame.save(buf,'JPEG',quality=88)
                data += struct.pack('<I',buf.tell()) + buf.getvalue()
                n += 1
                if n > 900 or len(data)+n*6400+16 > 16<<20:
                    raise ValueError('shorten clip or reduce canvas')
        except BaseException:
            proc.kill()
            raise
    if proc.returncode or not n:
        raise ValueError('invalid video')
    pcm = subprocess.check_output(cmd+['-map','0:a:0','-af',
        f'aresample=48000:async=1:first_pts=0,apad,atrim=end_sample={n*1600}',
        '-ac','2','-f','s16le','-'])
    if len(pcm)!=6400*n:
        raise ValueError('missing audio')
    payload = struct.pack('<4sIII',b'MJF1',w,h,n)+data+pcm
    out.parent.mkdir(parents=True,exist_ok=True)
    still.parent.mkdir(parents=True,exist_ok=True)
    if fit is None:
        poster = poster.resize((450,150),Image.Resampling.LANCZOS)
    poster.save(still,'DDS')
    out.write_bytes(payload)
    print(out,w,h,n,len(payload))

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
    a=p.parse_args()
    if a.window:
        if a.width is not None or a.height is not None:
            p.error('choose either --window W H or legacy width height')
        pack(a.source, a.movie, a.poster, *a.window, fit=a.fit or 'contain')
    else:
        if a.fit or a.width is None or a.height is None:
            p.error('use --window W H [--fit contain|cover] or legacy width height')
        pack(a.source, a.movie, a.poster, a.width, a.height)
