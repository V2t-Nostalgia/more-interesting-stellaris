# SPDX-License-Identifier: MIT
"""Original orbit studies for the two examples. Source raster equals the native canvas."""
from pathlib import Path
import math, struct, io
import numpy as np
from PIL import Image,ImageDraw
names=['403','404','405','406','abilities','name']
def create(dest,decl,size):
    dest.mkdir(parents=True,exist_ok=True)
    W,H=size
    for k,name in enumerate(names):
        if '/'+name+'.mjf' not in decl:continue
        rng=np.random.default_rng(903+k)
        accent=np.array([(65,211,229),(255,154,55),(150,100,251),(68,145,247),(255,83,124),(52,236,162)][k])
        x0=int(W*[.34,.66,.52,.24,.72,.43][k]); y0=int(H*.51)
        R=int(H*[.33,.39,.46,.58,.49,.35][k])
        y,x=np.mgrid[:H,:W]
        X=(x-x0)/R;Y=(y-y0)/R
        r=np.hypot(X,Y);z=np.sqrt(np.clip(1-r*r,0,1))
        sky=np.array([3,8,22])+accent*(.19*np.exp(-np.abs(Y-.42*np.sin(X*1.7+k))*(2+.65*np.sin(X*7)))+.38*np.exp(-np.maximum(r-1,0)*5))[...,None]
        for j in range(5):
            grid=rng.random((4*2**j,9*2**j)).astype('f')
            sky*=.64+.73*np.asarray(Image.fromarray(grid).resize(size,Image.Resampling.BICUBIC))[:,:,None]
        sky=np.uint8(sky.clip(0,255))
        idx=r<1
        a,b,c=X[idx],Y[idx],z[idx]
        lat=np.arcsin(b);lon=np.arctan2(a,c)
        light=np.clip(((-1)**k*.78*a-.55*b+.2*c),0,1)
        rim=(1-c)**4
        sky=Image.fromarray(sky)
        stars=[(rng.integers(W),rng.integers(H),rng.integers(65,230)) for _ in range(870)]
        with (dest/(name+'.mjf')).open('wb') as out:
            out.write(struct.pack('<4sIII',b'MJF1',W,H,180))
            for j in range(180):
                t=j/30
                im=sky.copy()
                draw=ImageDraw.Draw(im)
                for sx,sy,val in stars:
                    draw.point((int((sx-t*val/13)%W),int(sy)),(int(val*.8),int(val*.95),int(val)))
                u=lon+.38*t
                vortex=lat+.06*np.sin(u*6+k+lat*7)+.02*np.cos(11*u-17*lat)
                cloud=.62+.13*np.sin(vortex*36)+.11*np.cos(65*vortex+np.sin(17*u))+.08*np.sin(vortex*118+np.sin(10*u)*4)
                arr=np.array(im)
                arr[idx]=np.uint8((np.array([6,12,26])+accent*(cloud*light*1.4+rim*.8)[:,None]+(120*rim*light)[:,None]).clip(0,255))
                im=Image.fromarray(arr); draw=ImageDraw.Draw(im)
                for i in range(4):
                    angle=t*(.78+i*.07)+i*1.47+k
                    px=x0+int(R*1.63*math.cos(angle));py=y0+int(R*(.47*math.sin(angle)+.39*math.cos(angle)))
                    if math.sin(angle)<0 and (px-x0)**2+(py-y0)**2<R**2:continue
                    rad=3+i*2
                    draw.ellipse((px-rad,py-rad,px+rad,py+rad),fill='#101c30',outline=tuple(map(int,accent)))
                    draw.arc((px-rad,py-rad,px+rad,py+rad),185,285,fill='white',width=2)
                buf=io.BytesIO();im.save(buf,'JPEG',quality=90);data=buf.getvalue()
                out.write(struct.pack('<I',len(data)));out.write(data)
            t=np.arange(288000)/48000
            signal=3400*np.sin(math.tau*((247+71*k)*t+21*t*t))*np.minimum(1,np.minimum(t,6-t)*30)
            out.write(np.repeat(signal.astype('<i2'),2).tobytes())
