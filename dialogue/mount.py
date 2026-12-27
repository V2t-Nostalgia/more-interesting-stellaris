# SPDX-License-Identifier: MIT
"""Mount a transparent native video layer in the stock diplomatic portrait aperture."""
from pathlib import Path
from PIL import Image
import re

MASK = 'gfx/interface/diplomacy/diplomacy_portrait_mask.dds'

def size(game):
    with Image.open(game/MASK) as mask:
        if 'A' not in mask.getbands():
            raise ValueError('Expected a native portrait alpha mask')
        return mask.size

def mount(game,mod):
    gui='interface/diplomacy_event_view.gui'
    src=(game/gui).read_bytes()
    anchor=b'### EVENT DIPLO ###'
    positions=re.findall(rb'name\s*=\s*"portrait_background"\s*position\s*=\s*\{\s*x\s*=\s*(-?\d+)\s*y\s*=\s*(-?\d+)\s*\}',src)
    if len(positions)!=1 or src.count(anchor)!=1 or b'"mis_film"' in src:
        raise ValueError('unexpected diplomatic GUI')
    x,y=positions[0]
    (mod/'interface').mkdir(parents=True,exist_ok=True)
    (mod/gui).write_bytes(src.replace(anchor,b'''iconType = {
            name = "mis_film"
            spriteType = "GFX_mis_dialogue"
            position = { x = %s y = %s }
            alwaysTransparent = yes
        }
        '''%(x,y)+anchor))
    (mod/'interface/mis_dialogue.gfx').write_bytes(b'''spriteTypes = {
    spriteType = {
        name = "GFX_mis_dialogue"
        textureFile = "gfx/event_pictures/mis_dialogue.dds"
        masking_texture = "%s"
        alwaystransparent = yes
    }
}
'''%MASK.encode())
    image=mod/'gfx/event_pictures/mis_dialogue.dds'
    image.parent.mkdir(parents=True,exist_ok=True)
    Image.new('RGBA',size(game),(0,0,0,0)).save(image)
    return size(game)

if __name__=='__main__':
    import sys
    print(*mount(Path(sys.argv[1]),Path(sys.argv[2])))
