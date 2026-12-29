"""Detect writes and modifications even if old cache files already exist."""
from pathlib import Path
import subprocess
import sys
import tempfile

binary = Path(sys.argv[1]).resolve()
for legacy in (False, True):
    with tempfile.TemporaryDirectory() as tmp:
        root = Path(tmp)
        if legacy:
            for name in ("nsui-vc-zh-Hans-v1.bin", "nsui-vc-font.log",
                         "3ds/3dfc/cache/zh-Hans.3dfc", "3ds/3dfc/logs/demo.log"):
                p = root / "sdmc:" / name
                p.parent.mkdir(parents=True, exist_ok=True)
                p.write_bytes(b"invalid legacy data")

        def snapshot():
            return {p: (p.read_bytes(), p.stat().st_mtime_ns) if p.is_file() else None
                    for p in root.rglob("*")}

        before = snapshot()
        subprocess.run([binary], cwd=root, check=True)
        assert before == snapshot(), "unexpected filesystem change"
