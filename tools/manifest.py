import hashlib
from pathlib import Path

root = Path(__file__).resolve().parents[1]
inputs = ["prepare.py", "check_waf.py", "ffmpeg-probe.c", "sources.lock.json",
          "verify-app.py", "video-build.sh", "port/LICENSE", "native/Game.icns",
          "native/GameIcon.c", "native/build.sh", "native/main.m", "native/package.sh", "native/dmg.sh",
          "native/mod_catalog.h", "native/mod_menu.h", "native/mod_server.h",
          "patches/client.patch", "patches/engine.patch", "patches/freevgui.patch",
          "patches/mainui.patch"]

if __name__ == "__main__":
    rows = [f"{hashlib.sha256((root / name).read_bytes()).hexdigest()}  {name}\n"
            for name in sorted(inputs)]
    (root / "MANIFEST.sha256").write_text("".join(rows), encoding="utf-8")
