# SPDX-License-Identifier: MIT
"""Stage original relative include paths and publish the Windows build as a set."""
import os
from pathlib import Path
from shutil import copyfile
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]
WINDOWS = ROOT / "platform/windows"
OUT = ROOT / "out"
BIN = OUT / "bin"
PRODUCTS = (
    "d3d9.dll", "pub/mis_core.dll", "nat/mis_native.dll", "nat/mis_helm.dll",
    "nat/camera.dll", "music.dll", "posttext.dll", "film/eventfilm.dll",
    "gi_country.dll", "nat/station/local.dll", "MIS-Setup.exe",
)


def copy(source, target):
    target.parent.mkdir(parents=True, exist_ok=True)
    copyfile(source, target)


def stage(work):
    pub = work / "pub"
    nat = work / "nat"
    (work / "film").mkdir()
    copy(ROOT / "tools/build-windows.cmd", work / "build.cmd")
    for path in (
        "core/core.cmd", "core/exports.def", "src/dynamic_surface.cpp",
        "src/engine_adapter.cpp", "src/event_media.cpp", "eventfilm/player.cpp",
        "eventfilm/plugin.cpp", "plugins/music/plugin.cpp",
        "plugins/cinematography/plugin.cpp", "plugins/cinematography/spatial_provider.cpp",
        "examples/posttext/posttext.cpp", "demos/galaxyinternet/news/country.cpp",
        "tools/Install.cs", "tools/Setup.cs", "tools/Steam.cs",
    ):
        copy(ROOT / path, pub / path)
    for folder in ("core", "include", "eventfilm", "plugins/music", "plugins/cinematography",
                   "plugins/viewer", "plugins/input", "examples/posttext"):
        for src in (ROOT / folder).rglob("*"):
            rel = src.relative_to(ROOT)
            if "tests" in rel.parts or not src.is_file():
                continue
            if src.suffix in {".h", ".hpp", ".inc"} or (folder == "core" and src.suffix == ".cpp"):
                copy(src, pub / rel)
                if src.suffix != ".cpp" and (folder == "core" or folder.startswith("plugins/")):
                    copy(src, nat / "base" / rel)
    for name in ("follow.h", "look.h", "observer.h"):
        rel = Path("plugins/camera") / name
        copy(ROOT / rel, pub / rel)
        copy(ROOT / rel, nat / "base" / rel)
    # These author headers are shared. Keep the runtime-specific crossing,
    # members and module implementations in the Windows tree.
    for name in ("bearing.h", "guide.h", "lane.h", "passage.h", "control.h", "course.h", "seat.h"):
        copy(ROOT / "examples/helm" / name, nat / "base/plugins/camera" / name)
    copy(ROOT / "examples/helm_deck/deck.h", nat / "base/plugins/camera/deck.h")
    copy(ROOT / "examples/helm_movie/viewer.h", nat / "base/plugins/helm_movie/viewer.h")
    copy(pub / "core/exports.def", nat / "base/core/exports.def")
    for src in (ROOT / "third_party/json/include/nlohmann").rglob("*.hpp"):
        copy(src, nat / "vendor" / src.relative_to(ROOT / "third_party/json/include"))
    for folder, target in (
        ("provider", nat / "private"), ("runtime", nat / "rt"),
        ("station", nat / "station"), ("loader", work / "loader"),
        ("helm", nat / "base/plugins/camera"),
    ):
        for src in (WINDOWS / folder).rglob("*"):
            if src.is_file() and src.suffix in {".cpp", ".h", ".hpp", ".inc", ".py"}:
                dst = work if src.name == "dispatch.inc" else target
                copy(src, dst / src.relative_to(WINDOWS / folder))
    copy(WINDOWS / "movie_view.cpp", work / "movie_view.cpp")
    copy(WINDOWS / "read_view.cpp", nat / "read_view.cpp")


def main():
    OUT.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=OUT, prefix="w") as tmp:
        work = Path(tmp)
        stage(work)
        env = dict(os.environ, TMP=tmp, TEMP=tmp)
        subprocess.run(["cmd.exe", "/d", "/c", "build.cmd"],
                       cwd=work, env=env, check=True)
        for name in PRODUCTS:
            copy(work / name, BIN / Path(name).name)
    print("Built 10 DLLs and MIS-Setup.exe in out/bin")


if __name__ == "__main__":
    main()
