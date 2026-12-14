# Credits and source notices

Cry of Fear is by Team Psykskallar. This project is unofficial. Players supply the original [Steam game files](https://store.steampowered.com/app/223710/Cry_of_Fear/).

| Component | Upstream and notices |
| --- | --- |
| Engine | [Xash3D FWGS](https://github.com/FWGS/xash3d-fwgs) and [SiemON-SMX’s Cry of Fear fork](https://github.com/SiemON-SMX/xash3d-fwgs-COF). See the copyright and license headers in the pinned files. |
| Game libraries | [HLSDK Portable, CryOfFear branch](https://github.com/SiemON-SMX/hlsdk-portable/tree/CryOfFear). See the [Half-Life SDK license](notices/HLSDK.txt). |
| macOS compatibility | [dolyq-sq/cry-of-fear-macos](https://github.com/dolyq-sq/cry-of-fear-macos) provided selected UI and font fixes. Its [GPLv3 license](port/LICENSE) is preserved. |
| Menu and GUI | [MainUI](https://github.com/SiemON-SMX/mainui_cpp), including the font backend by a1batross, and [FreeVGUI](https://github.com/SiemON-SMX/freevgui). See the [FreeVGUI license](notices/FreeVGUI.txt). |
| Media and platform | [SDL2](https://github.com/libsdl-org/SDL/releases/tag/release-2.32.10) and [FFmpeg](https://ffmpeg.org/releases/). The package script collects their notices and notices for additional libraries in the app's Resources directory. |

The [dependency manifest](sources.lock.json) records the revisions and archive hashes. [Packaging](native/package.sh) lists the notices included in the local build. Review the terms for each component before distributing builds or source changes. No project-wide license is assigned by this document.
