"""Collect redistribution notices alongside the portable game."""
from importlib.metadata import distribution
from pathlib import Path
import shutil
import sys

out = Path(sys.argv[1]) / "licenses"
out.mkdir()
for name in ("pymunk", "cffi", "pyinstaller", "pygame-ce", "iroh"):
    dist = distribution(name)
    for entry in dist.files:
        if "licenses/" in str(entry) and entry.locate().is_file():
            shutil.copy(entry.locate(), out / (name + "-" + entry.name))
    (out / (name + ".txt")).write_text(str(dist.metadata), encoding="utf-8")
license_path = Path(sys.base_prefix) / "LICENSE.txt"
if license_path.exists():
    shutil.copy(license_path, out / "Python.txt")
