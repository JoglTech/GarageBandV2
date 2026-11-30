#!/usr/bin/env python3
"""Generates the application icons from src/app/icons/app/trumpet.svg.

    python3 tools/generate_app_icons.py

Outputs (all committed to the repository):
  src/app/platform/windows/app.ico   - embedded into the .exe (Explorer, taskbar)
  src/app/platform/macos/AppIcon.icns - app bundle icon (Finder, Dock)
  src/app/icons/appicon.png           - runtime window icon (all platforms)

Requirements: macOS (sips, iconutil) and Google Chrome (renders the SVG).
"""

import os
import shutil
import struct
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SVG = os.path.join(ROOT, "src/app/icons/app/trumpet.svg")
ICO = os.path.join(ROOT, "src/app/platform/windows/app.ico")
ICNS = os.path.join(ROOT, "src/app/platform/macos/AppIcon.icns")
PNG = os.path.join(ROOT, "src/app/icons/appicon.png")

CHROME = "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome"


def run(*args):
    subprocess.run(args, check=True, stdout=subprocess.DEVNULL, stderr=subprocess.DEVNULL)


def resize(src, dst, size):
    run("sips", "-z", str(size), str(size), src, "--out", dst)


def write_ico(path, pngs):
    """ICO container with embedded PNG images (supported since Windows Vista)."""
    entries, blobs = [], []
    offset = 6 + 16 * len(pngs)
    for size, file in pngs:
        data = open(file, "rb").read()
        dim = 0 if size >= 256 else size  # 0 means 256
        entries.append(struct.pack("<BBBBHHII", dim, dim, 0, 0, 1, 32, len(data), offset))
        blobs.append(data)
        offset += len(data)
    with open(path, "wb") as f:
        f.write(struct.pack("<HHH", 0, 1, len(pngs)))
        f.write(b"".join(entries))
        f.write(b"".join(blobs))


def main():
    if not os.path.exists(CHROME):
        sys.exit("Google Chrome is required to render the SVG.")
    tmp = tempfile.mkdtemp()
    try:
        master = os.path.join(tmp, "master.png")
        run(CHROME, "--headless=new", "--disable-gpu", "--hide-scrollbars",
            "--default-background-color=00000000", "--window-size=1024,1024",
            f"--screenshot={master}", "file://" + SVG)

        # Windows .ico
        sizes = [16, 24, 32, 48, 64, 128, 256]
        pngs = []
        for s in sizes:
            out = os.path.join(tmp, f"ico_{s}.png")
            resize(master, out, s)
            pngs.append((s, out))
        os.makedirs(os.path.dirname(ICO), exist_ok=True)
        write_ico(ICO, pngs)

        # macOS .icns
        iconset = os.path.join(tmp, "AppIcon.iconset")
        os.makedirs(iconset)
        for s in [16, 32, 128, 256, 512]:
            resize(master, os.path.join(iconset, f"icon_{s}x{s}.png"), s)
            resize(master, os.path.join(iconset, f"icon_{s}x{s}@2x.png"), s * 2)
        os.makedirs(os.path.dirname(ICNS), exist_ok=True)
        run("iconutil", "-c", "icns", iconset, "-o", ICNS)

        # Runtime window icon (without ICC profile: plain sRGB PNG is safest for Qt)
        resize(master, PNG, 256)
        run("sips", "--deleteColorManagementProperties", PNG)
    finally:
        shutil.rmtree(tmp)
    for p in (ICO, ICNS, PNG):
        print("wrote", os.path.relpath(p, ROOT), os.path.getsize(p), "bytes")


if __name__ == "__main__":
    main()
