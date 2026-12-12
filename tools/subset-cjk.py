#!/usr/bin/env python3
"""Regenerate the Chinese font subsets embedded in Lumen.

Only the CJK characters used by src/i18n.c are kept, so the binary stays
small. Run `make fonts` after changing the Chinese strings. Needs fonttools
and Noto Sans CJK (Arch: noto-fonts-cjk); the SIL OFL 1.1 applies.
"""
import pathlib
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SOURCE = ROOT / "src" / "i18n.c"
OUT = ROOT / "assets" / "fonts"
COLLECTIONS = {
    "NotoSansSC-Regular-subset.otf": "/usr/share/fonts/noto-cjk/NotoSansCJK-Regular.ttc",
    "NotoSansSC-Bold-subset.otf": "/usr/share/fonts/noto-cjk/NotoSansCJK-Bold.ttc",
}
SC_INDEX = 2  # JP, KR, SC, TC, HK in the Noto CJK collections


def cjk_chars(text: str) -> str:
    # CJK symbols and punctuation, ideographs and fullwidth forms
    return "".join(sorted({c for c in text if ord(c) >= 0x2E80}))


def main() -> int:
    chars = cjk_chars(SOURCE.read_text(encoding="utf-8"))
    print(f"{len(chars)} CJK characters")
    for name, collection in COLLECTIONS.items():
        subprocess.run(
            ["pyftsubset", collection, f"--font-number={SC_INDEX}", f"--text={chars}",
             "--layout-features=*", "--no-hinting", "--desubroutinize",
             f"--output-file={OUT / name}"],
            check=True,
        )
        print(f"{name}: {(OUT / name).stat().st_size // 1024} KiB")
    return 0


if __name__ == "__main__":
    sys.exit(main())
