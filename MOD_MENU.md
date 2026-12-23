# Single-player mod menu

The menu is built into [Preview 0.1.3](https://github.com/aduced/cry-of-fear-apple-silicon/releases/tag/v0.1.3). Follow the [Mac installation guide](README.md#install-and-play) to get the app. No separate mod download is needed.

Start or load a local single-player game. Once you have control, press **F6** (or **Fn + F6** if macOS uses the key for a system function). The menu pauses play and releases the mouse. Click a tab or use the left and right arrows outside the console. Press **F6** or **Esc** to resume.

All switches start off and movement starts at 100%. **Reset all cheats** restores those defaults. The switches clear on disconnect. The game keeps them out of your saves. Inventory, health, position and changes to the world can still be saved. **Keep a separate save before experimenting.** Reset leaves those changes in place.

## Controls

| Tab | What you can do |
| --- | --- |
| Player | Toggle god mode, infinite health, infinite stamina, infinite ammo, no reload, noclip or one-hit kill. Use **−** and **+** to change movement speed from 25% to 300%. Restore health or refill carried guns once. |
| Visuals | Mark enemies and pickups through walls, enable fullbright or disable distance fog. Resume play to see the changes. |
| Weapons & Items | Start typing a name or entity ID. Click a row to give it, or press Return for one result. Browse with the wheel, arrow keys or Page Up and Page Down. |
| Console | Run engine commands with Return or **Run**. Use Up and Down for history, Tab for completion and the wheel to scroll output. |
| Settings | Review save precautions and reset the menu options. |

## Console examples

| Command | Action |
| --- | --- |
| `cof_list` | List available entity identifiers. Add a search term such as `cof_list glock` or `cof_list monster`. |
| `cof_give weapon_glock` | Give a Glock. |
| `cof_give ammo_glock` | Give one magazine. |
| `cof_give item_key fuse` | Put a fuse in an open inventory slot. |
| `cof_spawn weapon_glock` | Place a pickup on the floor ahead. Ammo and items use the same identifiers as `cof_give`. |
| `cof_spawn monster_slower` | Spawn an enemy ahead of you. Face an open area with a level floor. |
| `cof_refill` | Fill magazines and reserves for carried guns. |
| `cof_heal` | Restore health up to the current story limit. |
| `cof_status` | Show health, stamina, active flags, weapons, ammunition and inventory. |
| `cof_reset` | Turn off all menu switches and restore 100% speed. |
| `cof_menu` | Open or close the menu. |

## Limits

- The menu requires an active local, single-player game. It stays out of multiplayer, co-op, demo playback and the main and load menus. Close in-game panels before pressing F6. Engine commands keep their existing restrictions.
- God mode blocks incoming damage. Infinite health restores health to the current cap. Story events may still force a death. One-hit kill excludes bosses and scripted actors. Infinite ammo maintains gun reserves. No reload keeps magazines topped up during play.
- Speed and noclip affect normal movement. Return to open ground before disabling noclip. Skipping triggers or acquiring puzzle items early can break progression. A key alone cannot complete a map script.
- The catalog includes 31 weapon IDs (six aliases), 11 ammo types, four other pickups and 65 inventory item variants. Normal inventory limits apply. Script-only entries and entries without usable models are listed for reference. Soda can be consumed with `cof_give item_sodacan` and has no world model.
- Enemy spawning is limited to 12 tested classes. Use `cof_list monster` for the current list. The [catalog](native/mod_catalog.h) defines the allowed IDs. ESP draws up to 80 labels for targets within the current view, even through walls. Hidden entities and collected pickups are excluded. Fullbright affects world lighting. Scripted screen effects may remain.
- The console shares the engine's command history. Reset only changes the menu options. It cannot reverse arbitrary console commands.
