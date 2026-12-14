from pathlib import Path
import argparse
import hashlib
import zipfile
import re
import subprocess

def run(*cmd):
    return subprocess.check_output(cmd, text=True).strip()

def check_runtime_contents(contents):
    forbidden = {"cryoffear", "cry of fear data", "steamapps", "depot_223711",
                 "steamlocation.txt", "steam_appid.txt", "liblist.gam", "save"}
    game_types = {".bsp", ".wad", ".mdl", ".spr", ".exe", ".dll", ".asi", ".sav",
                  ".cof", ".tga", ".avi", ".wav", ".mp3", ".pak", ".log"}
    for item in contents.rglob("*"):
        rel = item.relative_to(contents)
        if item.name.lower() in forbidden or item.suffix.lower() in game_types:
            raise SystemExit(f"Unexpected local game or player file in runtime bundle: {rel}")
        if item.is_symlink():
            if item.readlink().is_absolute() or contents not in item.resolve(strict=True).parents:
                raise SystemExit(f"Non-portable symlink in bundle: {rel}")
        if rel.parts[0] == "Resources" and not (
            rel.parts[1:] in [(), ("Game.icns",), ("extras.pk3",), ("Notices",)]
            or (len(rel.parts) == 3 and rel.parts[1] == "Notices" and item.suffix == ".txt")
        ):
            raise SystemExit(f"Unexpected resource in runtime bundle: {rel}")

    if contents.is_symlink() or list(contents.parent.iterdir()) != [contents]:
        raise SystemExit("The runtime must contain only its Contents directory")
    expected = {"Info.plist", "MacOS/Cry of Fear", "_CodeSignature/CodeResources",
                "Resources/extras.pk3", "Resources/Game.icns"}
    expected.update("Frameworks/" + name + ".dylib" for name in
                    ("libxash", "libmenu", "filesystem_stdio", "libref_gl", "client_arm64", "hl_arm64"))
    for path in contents.rglob("*"):
        rel = path.relative_to(contents).as_posix()
        if path.is_symlink():
            if not rel.startswith("Frameworks/SDL2.framework/"):
                raise SystemExit(f"Unexpected symlink in runtime: {rel}")
            continue
        if not path.is_file():
            continue
        if rel not in expected and not rel.startswith(("Frameworks/SDL2.framework/", "Resources/Notices/")):
            raise SystemExit(f"Unexpected file in runtime: {rel}")
        data = path.read_bytes()
        if re.search(rb"STEAM_\d+:\d+:\d+|(?<!\d)7656119\d{10}(?!\d)", data):
            raise SystemExit(f"Steam account identifier in {rel}")
        if any(marker in data for marker in (b"/private/var/folders/", b"Test terminal ready", b"-playdriver")):
            raise SystemExit(f"Test instrumentation or private build path in {rel}")
        homes = set(re.findall(rb"/Users/([\w.-]+)", data))
        allowed = {b"runner", b"bob"} if rel.startswith("Frameworks/SDL2.framework/") else set()
        if homes - allowed:
            raise SystemExit(f"Local home directory in {rel}")

    digest = hashlib.sha256()
    with zipfile.ZipFile(contents/"Resources/extras.pk3") as archive:
        for name in sorted(archive.namelist()):
            digest.update(name.encode() + b"\0" + hashlib.sha256(archive.read(name)).digest())
    if digest.hexdigest() != "5938bf3b07e73195f5c6f4134c1ea292a997f6abfdecb12c274115cebb7618a9":
        raise SystemExit("Unexpected engine extras. Review the archive before packaging.")

def verify(app, runtime_only=False):
    bundle = app.resolve(strict=True)
    contents = bundle/"Contents"
    if runtime_only:
        check_runtime_contents(contents)
    framework = contents/"Frameworks"
    run("plutil", "-lint", str(contents/"Info.plist"))
    run("codesign", "--verify", "--strict", "--deep", str(bundle))
    binaries = [contents/"MacOS"/"Cry of Fear", framework/"SDL2.framework/Versions/A/SDL2",
                *(framework/name for name in ("libxash.dylib", "filesystem_stdio.dylib",
                  "libref_gl.dylib", "libmenu.dylib", "client_arm64.dylib", "hl_arm64.dylib"))]
    for path in binaries:
        if not path.is_file() or run("lipo", "-archs", str(path)) != "arm64":
            raise SystemExit("Expected a single ARM64 slice in " + str(path))
        for line in run("otool", "-L", str(path)).splitlines()[1:]:
            dep = line.strip().split(" (compatibility version", 1)[0]
            if not dep.startswith(("/System/Library/", "/usr/lib/", "@rpath/", "@executable_path/", "@loader_path/")):
                raise SystemExit("Unexpected dependency " + dep + " in " + str(path))
        print("arm64", path.relative_to(contents))
    print("Validated plist, code signatures, eight ARM64 images and their direct load paths.")

if __name__ == "__main__":
    parser = argparse.ArgumentParser(description="Verify the native Apple Silicon app bundle.")
    parser.add_argument("app", type=Path, nargs="?", default=Path(__file__).resolve().parent/"release/Cry of Fear.app")
    parser.add_argument("--runtime-only", action="store_true", help="reject game data and player files")
    args = parser.parse_args()
    verify(args.app, args.runtime_only)
