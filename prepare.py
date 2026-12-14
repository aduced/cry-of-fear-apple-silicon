import hashlib
import json
import os
from pathlib import Path
import platform
import re
import subprocess

ROOT = Path(__file__).resolve().parent
ENV = dict(os.environ, GIT_ALLOW_PROTOCOL="https", GIT_TERMINAL_PROMPT="0",
           PATH="/usr/bin:/bin:/usr/sbin:/sbin")

def run(*cmd, cwd=ROOT, capture=False):
    result = subprocess.run(cmd, cwd=cwd, env=ENV, check=True,
                            stdout=subprocess.PIPE if capture else None, text=True)
    if capture:
        return result.stdout.strip()

def git(path, *args, capture=False):
    return run("git", "-c", "core.hooksPath=/dev/null", "-c", "core.autocrlf=false",
               "-c", "core.whitespace=cr-at-eol", "-c", "submodule.recurse=false",
               *args, cwd=ROOT/path, capture=capture)

def require(ok, reason):
    if not ok:
        raise SystemExit(reason)

def check_digest(name, expected):
    actual = hashlib.sha256((ROOT/name).read_bytes()).hexdigest()
    require(actual == expected, "SHA-256 mismatch for " + name)

def remove_account_checks(path):
    player = ROOT/path/"dlls/player.cpp"
    check = rb'!strcmp\( GETPLAYERAUTHID\( edict\(\) \), "STEAM_\d+:\d+:\d+" \)'
    cleaned, count = re.subn(check, b"0", player.read_bytes())
    require(count == 7 and not re.search(rb"STEAM_\d+:\d+:\d+", cleaned),
            "Review the upstream account checks before building.")
    player.write_bytes(cleaned)
    git(path, "add", "--", "dlls/player.cpp")

def checkout(sources):
    for path, pin in sources.items():
        if "/" in path:
            parent = max((p for p in sources if path.startswith(p + "/")), key=len)
            sub = path[len(parent) + 1:]
            recorded = git(parent, "rev-parse", "HEAD:" + sub, capture=True)
            require(recorded == pin["commit"], "Submodule revision mismatch for " + path)
            git(parent, "submodule", "update", "--init", "--checkout", "--depth", "1", "--", sub)
        else:
            (ROOT/path).mkdir()
            git(path, "init", "--quiet")
            git(path, "remote", "add", "origin", pin["url"])
            git(path, "fetch", "--depth=1", "--no-tags", "--no-recurse-submodules", "origin", pin["commit"])
            git(path, "checkout", "--quiet", "--detach", "FETCH_HEAD")
        require(git(path, "rev-parse", "HEAD", capture=True) == pin["commit"], "Unexpected HEAD in " + path)
        require(git(path, "remote", "get-url", "origin", capture=True) == pin["url"], "Unexpected remote in " + path)
    apply_patches(sources)

def apply_patches(sources):
    for path, pin in sources.items():
        if "patch" not in pin:
            continue
        git(path, "apply", "--index", "--whitespace=error-all", str(ROOT/pin["patch"]))
        require(git(path, "write-tree", capture=True) == pin["patched_tree"], "Patched tree mismatch in " + path)
        if path == "client":
            remove_account_checks(path)
            require(git(path, "write-tree", capture=True) == pin["runtime_tree"], "Runtime tree mismatch in " + path)
        print("Verified source tree", path, pin.get("runtime_tree", pin["patched_tree"]))

def prepare():
    require(platform.system() == "Darwin" and platform.machine() == "arm64",
            "Use an ARM64 shell on Apple Silicon macOS.")
    run("shasum", "-a", "256", "-c", "MANIFEST.sha256")
    lock = json.loads((ROOT/"sources.lock.json").read_text())
    for name in ("engine", "client", "SDL2.framework", "ffmpeg-src", "ffmpeg-install", "sdl-volume"):
        require(not os.path.lexists(ROOT/name), "Extract the kit in a fresh folder. Found " + name)
    checkout(lock["sources"])
    for name, digest in lock["waf_sha256"].items():
        check_digest(name, digest)
    for name, pin in lock["archives"].items():
        if not (ROOT/name).exists():
            run("curl", "-q", "-fsSL", "--proto", "=https", "--proto-redir", "=https",
                "--retry", "2", pin["url"], "-o", name)
        check_digest(name, pin["sha256"])
    mount = ROOT/"sdl-volume"
    mount.mkdir()
    run("hdiutil", "attach", "-nobrowse", "-readonly", "-mountpoint", str(mount), "SDL2.dmg")
    try:
        framework = mount/"SDL2.framework"
        run("codesign", "--verify", "--deep", "--strict", str(framework))
        run("ditto", str(framework), "SDL2.framework")
    finally:
        run("hdiutil", "detach", str(mount))
    if mount.is_dir():
        mount.rmdir()
    run("codesign", "--verify", "--deep", "--strict", "SDL2.framework")
    print("Pinned sources, patch trees, Waf hashes, SDL2 and FFmpeg archives verified.")
    print("Review the source before starting a build. See README.md.")

if __name__ == "__main__":
    prepare()
