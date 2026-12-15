# Test coverage and known issues

These results cover Apple Silicon development builds. Repeat the checks on each release candidate before publishing.

| Check | Observed result |
| --- | --- |
| Native execution | The launcher, SDL2, engine, renderer, filesystem, menu, client and server each had one ARM64 slice. The process reported `translated=0 query=0`. |
| Separate game data | A freshly packaged runtime passed strict signature and linkage checks and found the Steam content in a separate location. The runtime-only check rejected the locally populated app. |
| Startup | Both intro videos played. The 3D menu loaded and a mouse selection of New Game on Medium started the intro. |
| Campaign | Keyboard movement, inventory, subtitles and transitions between the first two apartment areas were exercised. Direct loads of 83 distinct maps reached local client sign-on, including five ending maps. |
| Saves | A test build triggered an apartment tape recorder and sent double-clicks through the slot UI. The save, preview and timestamped label were written. Loading that slot returned to the apartment. |
| Display | The app switched from fullscreen to a window and back on a Retina display. The HUD stayed near the lower edge after resizing the window. |
| Audio | CoreAudio initialized at 44.1 kHz. The local PCM cache converted 58 WAV files without failures. Automated tests used silent audio. |
| Font performance | The slowest measured 64-pixel menu font build went from 4.81 to 0.11 seconds. Fourteen rendered font bitmaps matched byte for byte. |

## Earlier campaign regression checks

The installed app signed on to 83 distinct maps in an isolated profile. Its log contained no engine errors, crashes or missing animation reports. The app passed strict code-signature verification and its process reported `translated=0 query=0`.

A separate instrumented Medium run began at the 3D menu, completed the opening camera puzzle with simulated controls, and reached the first ending through 93 player transfers. After the opening, a test controller positioned the player at triggers and activated ending scripts. Separate branch tests reached all five ending routes. The same game libraries as the installed app passed an apartment tape-recorder save and reload. All tests used separate saves. The installed app contains no test controller.

The fixes cover a transition crash in decal rendering, a missing player reference on returning to a map, model sequence aliases, sound paths, music fades, foliage and credits. The native mixer produced stereo music and nonzero output for menu clicks, the train and the extensionless ambience file. All 191 MP3s decoded. All 3,471 explicit map audio references resolved.

## Known limitations

- Full unassisted progression through puzzles, combat, story choices and ending unlocks remains unverified. The assisted runs use a test controller to reach triggers after the opening puzzle.
- Seventeen distinct model sound paths have no matching WAV in the local installation. These include cutscene footsteps and optional item cues. The impact on normal play is unknown. Windows audio mix, synchronization and visual parity remain unverified.
- Six random spawn markers in `c_buscity` name a missing creature class. They keep the original empty outcomes. Two unused transition brushes have no matching landmarks and are excluded from save-link enumeration.
- Some legacy configuration commands remain unsupported. SDL reported an unsupported operation during display changes even though the requested sizes were reached. Online play is disabled.

## Preview 0.1.2 disk image

The app ran directly from the read-only image with an isolated profile and external game data. All eight binaries passed the ARM64 and signature checks. The game signed on to 83 distinct maps and exited normally. The image contained only the runtime and an Applications shortcut. No nonempty file among the 98 runtime files and 157 engine archive entries matched any of the 6,285 local game and profile files checked.

The following tests used a separate input controller with the same client and server binaries as the disk image. The controller is absent from the release.

- **Café computer.** Keyboard and mouse logins both worked. The keyboard check covered editing, switching fields, an incorrect attempt, closing and reopening the panel, and a successful retry.
- **Notes and saves.** A code survived a map change, save, quit and reload. It opened the corresponding padlock. In a test save with the café code removed, the notebook recovered the same code and the padlock opened. A tape-recorder save reloaded through the slot menu and again in the installed app.
- **Other puzzles.** The basement keypad accepted fresh input after cancellation by keyboard and mouse. The mobile phone showed each digit once and cleared on reopening. Both input methods worked on the landline. The boiler and statue tests triggered their completion events.

An assisted campaign run with the release client and server reached the first ending with 93 player transfers. The controller completed the opening camera puzzle with simulated input and then placed the player at transition triggers. All 91 expected triggers matched. Separate branch checks reached the other four ending routes. A separate restart test confirmed that ending unlocks persisted in the player profile without changing the original Steam files.

Older saves may lack the data needed to recover a previously collected code. If a clue is missing, try an earlier save from before you collected it.

## Preview 0.1.1 disk image

The build removes seven upstream Steam account checks before compilation. The runtime verifier rejected the previous library and accepted the rebuilt app. A read-only mount passed signature and native ARM64 checks. With a separate profile and external game files, the app loaded the menu, intro and first apartment and exited normally. The privacy scan checked 98 bundled files and 157 entries in the engine archive against 6,275 local game and profile files and found no exact matches.

## Preview 0.1.0 disk image

The mounted, read-only image passed the signature and ARM64 checks. With a separate test profile and a saved path to external game data, the runtime loaded the 3D menu, intro and first apartment and exited normally. The image contains only the runtime and an Applications shortcut. Comparing app files and unpacked engine extras with 6,275 local Steam and profile files found no exact matches.

The external-data check used a preconfigured folder. The interactive Steam handoff, clean-account download, folder picker and first launch after a browser download still need testing.

## Before a public release

- Build from a fresh checkout on another Mac. Verify the runtime without bundled game files and test the first-launch Steam folder picker.
- Check windowed and fullscreen play, input, sound and save restoration after quitting and reopening the app. Test with a fresh profile and backed-up saves.
- Review upstream notices, source availability and distribution terms. Review signing and notarization for the intended delivery method. Local developer builds use an ad hoc signature.
- Inspect the final archive contents. Distribute only the reviewed runtime. Keep Steam content, local paths, logs and saves private.

The latest log is `~/Library/Application Support/Cry of Fear/Logs/Latest.log`. Older portable installations use `Cry of Fear Data/Logs/Latest.log` beside the app. For reports, give the Mac model, macOS version, map, steps and expected result. Redact personal paths and account details from log excerpts.
