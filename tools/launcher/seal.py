# SPDX-License-Identifier: MPL-2.0
from pathlib import Path as P
import hashlib,json,sys,ctypes as c,shutil
from ctypes import wintypes as w
def sha(p):
 h=hashlib.sha256()
 with p.open('rb') as f:
  for part in iter(lambda:f.read(1048576),b''):h.update(part)
 return h.hexdigest()
def seal(template,folder,review):
 folder=P(folder);out=folder/'Start.exe'
 if out.exists():raise FileExistsError(out)
 data=folder/'data'
 seen={p.relative_to(data).as_posix():sha(p) for p in data.rglob('*') if p.is_file()}
 if seen!=review['payload'] or not {'game/mis_core.dll','game/d3d9.dll','userdir/dlc_load.json'}<=seen.keys():raise ValueError('Review payload mismatch')
 if not review['root'].get('stellaris.exe') or not review['assets']:raise ValueError('Missing game inventory')
 for k in seen:
  if not k.startswith(('game/','userdir/')) or k.startswith(('userdir/save games/','userdir/continue_game')):raise ValueError(k)
 blob=json.dumps(review,sort_keys=True,separators=(',',':')).encode()
 api=c.WinDLL('kernel32',use_last_error=True)
 begin=api.BeginUpdateResourceW;begin.argtypes=[w.LPCWSTR,w.BOOL];begin.restype=w.HANDLE
 update=api.UpdateResourceW;update.argtypes=[w.HANDLE,c.c_void_p,c.c_void_p,w.WORD,c.c_void_p,w.DWORD]
 end=api.EndUpdateResourceW;end.argtypes=[w.HANDLE,w.BOOL]
 tmp=folder/'Start.pending'
 with P(template).open('rb') as f,tmp.open('xb') as g:shutil.copyfileobj(f,g)
 h=begin(str(tmp),False)
 if not h:raise c.WinError(c.get_last_error())
 if not update(h,10,101,0,blob,len(blob)):
  err=c.get_last_error();end(h,True);raise c.WinError(err)
 if not end(h,False):raise c.WinError(c.get_last_error())
 tmp.rename(out);return sha(out)
if __name__=='__main__':
 template,folder,review=sys.argv[1:]
 print(seal(template,folder,json.loads(P(review).read_bytes())))
