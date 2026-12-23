<p align="center">
  <img src="docs/banner.svg" width="100%" alt="Cry of Fear for Apple Silicon">
</p>

<p align="center">
  <strong>Play the single-player campaign natively on your Mac.</strong><br>
  Apple Silicon · macOS 27.2 or later · Free game files from Steam
</p>

<p align="center">
  <a href="https://github.com/aduced/cry-of-fear-apple-silicon/releases/download/v0.1.3/Cry-of-Fear-Apple-Silicon.dmg"><img src="docs/download-mac.svg" width="258" alt="Download Cry of Fear for Mac as a DMG"></a><br>
  <strong>Preview 0.1.3</strong> · <a href="https://github.com/aduced/cry-of-fear-apple-silicon/releases/tag/v0.1.3">Release notes</a> · <a href="https://github.com/aduced/cry-of-fear-apple-silicon/releases/download/v0.1.3/Cry-of-Fear-Apple-Silicon.dmg.sha256">SHA-256</a>
</p>

<p align="center">
  <a href="docs/village.png"><img src="docs/village.png" width="32%" alt="An empty village street at dusk"></a>
  <a href="docs/hallway.png"><img src="docs/hallway.png" width="32%" alt="First-person view down a dim apartment corridor"></a>
  <a href="docs/lakeside.png"><img src="docs/lakeside.png" width="32%" alt="A wooden pier leading out across a lake"></a>
</p>

> **New in 0.1.3** · Press <kbd>F6</kbd> during play to open the [single-player mod menu](#single-player-mod-menu). All cheats start off.

## Install and play

1. **Get the game.** Sign in to [Steam for Mac](https://store.steampowered.com/about/) and add [Cry of Fear](https://store.steampowered.com/app/223710/Cry_of_Fear/) to your library for free.
2. **Install the app.** Open the [Mac DMG](https://github.com/aduced/cry-of-fear-apple-silicon/releases/download/v0.1.3/Cry-of-Fear-Apple-Silicon.dmg), drag **Cry of Fear** to **Applications**, then open it from there.
3. **Download the files once.** Click **Copy Command & Open Steam**. In the Steam **Console**, press **⌘V** and **Return**. When Steam says **Depot download complete**, click **Check Again** in the app and choose **New Game**.

**Updating?** Quit the game and replace the app in Applications. Keep your Steam files and save folder.

**Already have the Windows game files?** If the app asks, select **Choose Folder** and choose your **Cry of Fear** installation, **depot_223711** or the **cryoffear** folder inside it. Keep that folder on your Mac.

## Single-player mod menu

Start or load a local game. Once you have control, press <kbd>F6</kbd> to pause and open the menu. If macOS uses that key for a system function, try <kbd>Fn</kbd> + <kbd>F6</kbd>. Press <kbd>F6</kbd> or <kbd>Esc</kbd> to resume.

<p align="center">
  <img src="docs/single-player-menu.png" width="680" alt="The F6 menu on the Player tab with every cheat off and movement speed at 100%">
</p>

- **Player** lets you change movement speed, turn on god mode or noclip, keep stamina and ammo full, or restore health once.
- **Visuals** can highlight enemies and pickups through walls, brighten the world or clear fog.
- **Weapons & Items** lets you search 111 usable entries, including weapon aliases. Try typing `glock` to see the pistol, magazine and tactical light.
- **Console** supports command history and Tab completion. Try `cof_list monster` for the 12 supported enemy types.
- **Settings** includes **Reset all cheats**, which turns off the switches and returns movement speed to 100%.

**Keep a separate save before experimenting.** Reset leaves inventory, health and world changes in place. Skipping a trigger with noclip can interrupt a puzzle.

[Read the menu guide and command examples](MOD_MENU.md)

## Setup help

The app runs natively on ARM64. You can play without Wine, Rosetta or developer tools.

<details>
<summary>macOS says it can’t verify the developer</summary>

This preview is ad hoc signed and has not been notarized by Apple. Only proceed if you trust the download. After attempting to open the app, go to **System Settings → Privacy & Security → Open Anyway**. See [Apple’s guide to safely opening apps](https://support.apple.com/en-us/102445).

</details>

<details>
<summary>Steam didn’t open or the files weren’t found</summary>

Open Steam and sign in. Enter `steam://open/console` in your browser’s address bar and allow it to open Steam. Paste this into the Steam **Console** and press **Return**.

```text
download_depot 223710 223711
```

Steam prints the download location when it finishes. Use **Choose Folder**, press **⌘⇧G**, and paste that path. The complete download includes `cryoffear/maps/c_intro.bsp` and `cryoffear/scriptsettings.dat`. If Steam reports a missing license, check that Cry of Fear is in the signed-in account’s library.

</details>

<details>
<summary>Controls, saves and updates</summary>

Move with **WASD**, look with the mouse, use **E** to interact and press **Tab** for inventory. Double-click a slot at a tape recorder to save.

In Finder, press **⌘⇧G** and enter `~/Library/Application Support/Cry of Fear/`. Back up the entire `cryoffear/save` folder. To update, replace just the app in Applications. Older installations with **Cry of Fear Data** beside the app continue using that profile.

</details>

## Preview status

The app on the 0.1.3 disk image loaded 83 maps and passed a save-and-reload test. Earlier assisted runs reached all five ending routes. A complete unassisted playthrough and some sound cues still need verification. [See testing and known issues](TESTING.md).

This is an unofficial community project. **Cry of Fear** is by Team Psykskallar. The DMG contains only the native runtime. Original Steam files and saves stay on your Mac.

[Build from source](BUILDING.md) · [Credits and licenses](THIRD_PARTY.md) · [Report an issue](https://github.com/aduced/cry-of-fear-apple-silicon/issues/new?template=bug_report.yml)
