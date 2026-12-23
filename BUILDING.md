# Cry of Fear native build kit

This kit rebuilds the native macOS runtime for a local Steam installation of Cry of Fear. It contains the Cocoa launcher, original app icon and icon generator, four source patches, dependency pins and build scripts. Game data and Windows executables are excluded. Keep the Steam files available for gameplay.

The [single-player mod menu](MOD_MENU.md) builds directly into the engine and game libraries. Keep the three `native/mod_*.h` files in the kit alongside the patches. See [the regression check](TESTING.md#preview-013-disk-image-and-mod-menu) to test a new app.

## Rebuild on an Apple Silicon Mac

Start in a fresh checkout of this repository. The local target uses the macOS 27.2 SDK, Apple clang, Command Line Tools, Git, Python 3 and a native ARM64 shell. Allow several gigabytes of free space. Keep the enclosing directory in the same location throughout compilation. From the repository root, review the local scripts and run the following commands.

~~~sh
shasum -a 256 -c MANIFEST.sha256
python3 prepare.py
python3 check_waf.py
~~~

The manifest checks the build inputs against their recorded SHA-256 hashes. The setup script retrieves the two pinned Git revisions, initializes only the listed submodules and applies each patch to a clean index. It also removes seven hardcoded Steam account checks from the game library before compilation. It compares the patched and final Git tree IDs to `sources.lock.json`, checks both Waf archives and both download hashes, then verifies and installs the SDL2 framework inside this directory. It requires internet access. If preparation stops partway through, use a fresh checkout.

Review the Waf wrappers, target `wscript` files, FFmpeg configure script and local build scripts before proceeding. The static Waf inspection parses the embedded Python sources and reports potentially relevant calls. It does not execute those modules or prove that a build is safe. The reference macOS installer is excluded from the build.

~~~sh
bash video-build.sh
APP="$PWD/release/Cry of Fear.app" bash native/build.sh
python3 verify-app.py --runtime-only "release/Cry of Fear.app"
~~~

The video build enables the AVI demuxer, Microsoft Video 1 decoder, PCM audio and scaling and resampling libraries. The engine and client build logs are `engine-config.log`, `engine-link.log`, `client-config.log`, `client-link.log` and `pack.log`. The app is locally ad hoc signed. The verification script checks the bundle signature, plist, ARM64 architecture and direct load paths. The `--runtime-only` option also checks for unexpected resources, Steam account IDs, game data, saves and Windows files. Always package into a clean location. Compiler versions, timestamps and signatures may affect binary hashes.

After reviewing intentional changes to build inputs, update the tracked checksums with `python3 tools/manifest.py` and inspect the diff. Keep local copies of game files and personal profiles outside the source tree.

## Local game data and runtime verification

Launch **release/Cry of Fear.app** in Finder. If prompted, choose your original Steam directory containing `cryoffear/maps/c_intro.bsp`. New installs keep settings, caches, saves and logs under `~/Library/Application Support/Cry of Fear/`. An existing **Cry of Fear Data** folder next to the app takes precedence. This kit leaves the original game installation in place. Keep the kit and game for local use and check the upstream licenses before sharing any part of a build.

To check the native module entry points without starting the campaign, run the command below after the launcher can locate your data.

~~~sh
COF_TEST_ROOT="$PWD/verification" "release/Cry of Fear.app/Contents/MacOS/Cry of Fear" --verify
~~~

A successful check exits with zero. The native probe should report `translated=0 query=0` outside a restrictive sandbox. The launcher checks each expected module symbol. This verification is separate from gameplay testing.

If the original files are installed inside a previously packaged app, point the test at its `Contents/Resources` directory by setting `COF_TEST_DATA` alongside `COF_TEST_ROOT`. A missing data directory causes exit status 3.

## Package the preview

After the runtime passes the checks, run the following from the repository root.

~~~sh
bash native/dmg.sh
(cd release && shasum -a 256 -c Cry-of-Fear-Apple-Silicon.dmg.sha256)
~~~

The disk image contains the app and an Applications shortcut. The packaging script checks the runtime before and after staging, verifies the compressed image and writes a SHA-256 checksum. Previous disk images and checksums must be moved before rerunning it. The runtime verifier compares the names and unpacked contents of the engine extras to the reviewed archive. If a tool re-renders the upstream artwork differently, review the changed files before updating the digest.

Use a private preview release for testing. Upload only the DMG and its checksum. Check distribution terms, Developer ID signing, notarization and a fresh install on a second Mac before making the release public.

## Sources and replay checks

The starting points are the [Cry of Fear engine](https://github.com/SiemON-SMX/xash3d-fwgs-COF), [CryOfFear SDK](https://github.com/SiemON-SMX/hlsdk-portable/tree/CryOfFear) and [FreeVGUI](https://github.com/SiemON-SMX/freevgui). Selected UI and font changes come from the [macOS port](https://github.com/dolyq-sq/cry-of-fear-macos). The port license is included under `port/LICENSE`. The packager also collects notices from the checked-out dependencies. The lock file lists all source revisions and the exact [SDL2](https://github.com/libsdl-org/SDL/releases/tag/release-2.32.10) and [FFmpeg](https://ffmpeg.org/releases/) archive hashes.

Each patch was replayed against its base revision in a temporary Git index and compared with the development source tree when the project was imported. The client patch includes both new headers. The FreeVGUI patch applies in `client/freevgui`. The menu font optimization applies in `engine/3rdparty/mainui`. Inspect changes after setup with the following commands.

~~~sh
git -C engine diff --cached --stat
git -C engine/3rdparty/mainui diff --cached --stat
git -C client diff --cached --stat
git -C client/freevgui diff --cached --stat
~~~
