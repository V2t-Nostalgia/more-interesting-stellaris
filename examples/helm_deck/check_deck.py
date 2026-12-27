# SPDX-License-Identifier: MIT
"""Read-only check of the stock deck example in one assembled Mod."""
from argparse import ArgumentParser
from pathlib import Path
import re


def check(root: Path) -> None:
    example = Path(__file__).resolve().parent

    def text(path):
        return path.read_text(encoding="utf-8-sig")

    def require(condition, where):
        if not condition:
            raise ValueError(str(where))

    gui = root / "interface/main.gui"
    host = re.sub(r"#.*", "", text(gui))
    require("viewer_movie" not in host, "remove the standalone viewer_movie button")
    for fragment in [example / "deck.gui.inc", example.parent / "helm/buttons.gui.inc"]:
        for line in text(fragment).splitlines():
            if "effectButtonType" not in line:
                continue
            name = re.search(r"\bname\s*=\s*(\w+)", line).group(1)
            matches = re.findall(r"\bname\s*=\s*" + re.escape(name) + r"\b", host)
            require(len(matches) == 1 and line.strip() in host, f"{gui}: {name}")

    for src, dst in [(example / "deck.txt", root / "common/button_effects/deck.txt"),
                     (example.parent / "helm/mod/common/button_effects/helm.txt",
                      root / "common/button_effects/helm.txt")]:
        require(text(src) == text(dst), dst)
    for lang in ("english", "simp_chinese"):
        name = f"deck_l_{lang}.yml"
        dst = root / "localisation" / lang / name
        require(text(dst) == text(example / name), dst)
    movie = example.parents[1] / "demos/movie/mod"
    for rel in ("common/inline_scripts/movie/pair.txt",
                "common/inline_scripts/movie/lens.txt",
                "localisation/simp_chinese/movie_l_simp_chinese.yml"):
        require(text(movie / rel) == text(root / rel), rel)
    for path, token in [("common/scripted_effects/movie.txt", "movie_home_open"),
                        ("common/inline_scripts/movie/pair.txt", "mis_camera_stern"),
                        ("interface/movie.gui", "movie_desk"),
                        ("events/movie.txt", "movie_home")]:
        require(token in text(root / path), path)


if __name__ == "__main__":
    parser = ArgumentParser(description=__doc__)
    parser.add_argument("mod", type=Path)
    args = parser.parse_args()
    check(args.mod)
    print("Deck example files verified")
