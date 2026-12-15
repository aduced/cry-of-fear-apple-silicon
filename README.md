# Cry of Fear for Apple Silicon

Play the single-player campaign on an Apple Silicon Mac with a native ARM64 app. No Wine, Rosetta or developer tools are needed for gameplay.

**[Download the Mac DMG](https://github.com/aduced/cry-of-fear-apple-silicon/releases/download/v0.1.2/Cry-of-Fear-Apple-Silicon.dmg)** · [Release notes and checksum](https://github.com/aduced/cry-of-fear-apple-silicon/releases/tag/v0.1.2)

**Preview 0.1.2** · Apple Silicon · macOS 27.2 or later

## Install and play

1. **Get the game.** Sign in to [Steam for Mac](https://store.steampowered.com/about/) and add [Cry of Fear](https://store.steampowered.com/app/223710/Cry_of_Fear/) to your library for free. The Steam store lists the Windows version. The app uses its original game files.
2. **Install the app.** Open the DMG, drag **Cry of Fear** to **Applications**, then open it from there.
3. **Download the files once.** Click **Copy Command & Open Steam**. In Steam’s **Console**, press **⌘V** and **Return**. When Steam says **Depot download complete**, go back to the app and click **Check Again**. Choose **New Game**.

**Already have the Steam files?** Skip the download. Click **Choose Folder** and select your **Cry of Fear** installation, **depot_223711**, or the **cryoffear** folder inside it. Keep that folder on your Mac.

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

## What changed in 0.1.2

The café computer now shows what you type. Press **Tab** to switch fields and **Return** to log in, or use the mouse. This update also fixes keypad and phone input, keeps newly collected codes in your notebook across saves, and preserves ending unlocks when you quit.

**Updating from an earlier preview?** Quit the game and replace the app in Applications. Keep your Steam files and save folder. If an old save is missing a clue, try loading a save from before you collected it.

## Preview status

The native runtime loaded 83 maps in testing. A trigger-assisted run reached the first ending, and separate tests covered the other four routes. A complete unassisted playthrough is still pending. Some sound cues remain unverified. [See testing and known issues](TESTING.md).

This is an unofficial community project. **Cry of Fear** is by Team Psykskallar. The download contains the runtime only. Original Steam content and player saves stay on your Mac.

[Build from source](BUILDING.md) · [Credits and licenses](THIRD_PARTY.md) · [Report an issue](https://github.com/aduced/cry-of-fear-apple-silicon/issues/new)
