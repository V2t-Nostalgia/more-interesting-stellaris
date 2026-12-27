from pathlib import Path
import sys, shutil, zipfile, struct

def upgrade(root, demos, assets, output):
    mod = root / "galaxyinternet"
    base = demos / "base/mod/galaxyinternet"
    gui = Path("interface/gir4.gui")
    gfx = Path("interface/gir4.gfx")
    events = Path("events/gir4.txt")
    more = Path("common/inline_scripts/gi/more.txt")
    src = (base / gui).read_bytes().replace(b"\r\n", b"\n")
    block = src[src.rindex(b"    containerWindowType = {"):]
    assert b'name = "gi_more"' in block
    old = (mod / gui).read_bytes().rstrip()
    assert old.endswith(b"}") and b'"gi_more"' not in old
    script = (mod / events).read_bytes()
    key = b"inline_script = gi/third"
    assert script.count(key) == 28 and b"gi/more" not in script
    sprites = (mod / gfx).read_bytes()
    pic = b'name = "GFX_gir4_postfilm" textureFile = "gfx/gir4/earth.dds"'
    assert sprites.count(pic) == 1
    assert struct.unpack("<4sIII", (assets / "post.mjf").read_bytes()[:16]) == (b"MJF1",540,177,180)
    assert struct.unpack_from("<II", (assets / "post.dds").read_bytes(),12) == (177,540)
    (mod / gui).write_bytes(old[:-1] + block)
    (mod / events).write_bytes(script.replace(key, key + b"\n    inline_script = gi/more"))
    (mod / gfx).write_bytes(sprites.replace(pic, pic.replace(b"earth.dds", b"post.dds")))
    shutil.copyfile(base / more, mod / more)
    shutil.copyfile(assets / "post.dds", mod / "gfx/gir4/post.dds")
    shutil.copyfile(assets / "post.mjf", mod / "mis/event_videos/post.mjf")
    with zipfile.ZipFile(output, "x", zipfile.ZIP_DEFLATED) as pack:
        pack.write(root / "galaxyinternet.mod", "galaxyinternet.mod")
        for p in sorted(mod.rglob("*")):
            if p.is_file():
                pack.write(p, p.relative_to(root))

if __name__ == "__main__":
    upgrade(*map(Path, sys.argv[1:]))
