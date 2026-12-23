import argparse
import os
from pathlib import Path
import re
import subprocess
import tempfile

root = Path(__file__).resolve().parents[1]

commands = """map c_apartment1
wait 285
cof_status
cof_give weapon_glock
wait 70
cof_give item_key fuse
cof_give ammo_glock
wait 15
cof_refill
cof_heal
cof_reset
wait 10
cof_status
savehack mod_check
wait 65
cof_spawn monster_slower
wait 20
load mod_check
wait 190
cof_status
cof_give item_padlock
cof_spawn unknown_entity
wait 12
map c_loadgame
wait 120
cof_give weapon_glock
wait 12
quit
"""

def check(log):
    expected = [
        r"Spawn Server: c_apartment1",
        r"\[COF\] Health .*Flags 0",
        r"\[COF\] Added Glock 19\.",
        r"\[COF\] Item added to inventory\.",
        r"\[COF\] Added Glock magazine\.",
        r"\[COF\] Carried weapons refilled\.",
        r"\[COF\] Health restored to the current limit\.",
        r"\[COF\] weapon_glock +Clip 15 +Reserve 150",
        r"\[COF\] inventoryitems/fuse\.txt",
        r"\[COF\] Spawned ahead of the player\.",
        r"Spawn Server: c_apartment1",
        r"\[COF\] Health .*Flags 0",
        r"\[COF\] weapon_glock +Clip 15 +Reserve 150",
        r"\[COF\] inventoryitems/fuse\.txt",
        r"\[COF\] This entry requires map scripts",
        r"\[COF\] Unknown entity",
        r"Spawn Server: c_loadgame",
        r"\[COF\] Available only in local single-player\.",
        r"Host_Main exited with 0"
    ]
    if re.search(r"Host_Error|Sys_Error|EXC_BAD_ACCESS", log):
        raise SystemExit("Game error during the mod menu test.")
    for pattern in expected:
        match = re.search(pattern, log)
        if not match:
            raise SystemExit(f"Missing or out-of-order result for {pattern}")
        log = log[match.end():]

def main():
    parser = argparse.ArgumentParser(description="Check single-player commands in a temporary profile.")
    parser.add_argument("app", type=Path)
    parser.add_argument("--data", type=Path, help="Original game folder containing cryoffear/maps")
    args = parser.parse_args()
    exe = (args.app / "Contents/MacOS/Cry of Fear").resolve(strict=True)
    parent = root / "verification"
    parent.mkdir(exist_ok=True)
    with tempfile.TemporaryDirectory(dir=parent) as folder:
        profile = Path(folder)
        (profile / "cryoffear").mkdir()
        (profile / "cryoffear/mod_check.cfg").write_text(commands, encoding="ascii")
        env = dict(os.environ, COF_TEST_ROOT=folder, SDL_AUDIODRIVER="dummy")
        if args.data:
            env["COF_TEST_DATA"] = str(args.data.resolve(strict=True))
        result = subprocess.run([str(exe), "-nomouse", "-offscreen", "-windowed", "-width", "640",
                                 "-height", "480", "-dev", "2", "-log", "-no3dmenu", "-nointro",
                                 "+exec", "mod_check.cfg"], cwd=profile, env=env, timeout=150)
        if result.returncode == 3:
            raise SystemExit("Game data unavailable. Pass --data with the Steam installation folder.")
        result.check_returncode()
        log = (profile / "Logs/Latest.log").read_text(errors="replace")
        check(log)
    print("Verified inventory, health, ammunition, enemy spawning, save restoration and command restrictions.")

if __name__ == "__main__":
    main()
