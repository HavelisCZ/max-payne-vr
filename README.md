# MP:N – HaveliSkywalker Edition

![MP:N](images/banner.jpg)

**MP:N** is a free, unofficial, fan-made VR mod for Meta Quest. It lets you play **your own copy** of *Max Payne Mobile* in full VR, with your hands, real reloading and room-scale movement.

This repository holds the source code, the downloads ([Releases](../../releases)), the changelog, the credits and the licences. The setup window reads [`update.json`](update.json) from here to tell players when a new version is out.

[Česky](#česky)

## Features

- Full 6DoF first-person VR: you aim with your hands and see your own arms or Max's body
- Manual reloading: magazines, slides, pumps, shells and revolver cylinders
- Holsters on your body, two-handed aiming, a weapon in each hand, throwing
- Max's house as the menu: weapon rack, workbench, settings board and calibration of every grip
- Cutscenes in VR, bullet time, left-handed play, comfort options
- Language packs: the launcher converts PC localisations you download yourself

## What you need

- A Meta Quest headset that can install apps from SideQuest
- Your own, legally obtained copy of **Max Payne Mobile 1.7 (64-bit, Android)**: [how to install and back it up](INSTALL_MAX_PAYNE_1.7.md)

**No game files are included.** The app contains no models, sounds, textures or code of the original game. Without your own copy it will not start the game.

## Installation

1. Download the APK from [Releases](../../releases) and install it with SideQuest.
2. Copy your own game files (APK and OBB) to the headset's `Download` folder. Step by step: [INSTALL_MAX_PAYNE_1.7.md](INSTALL_MAX_PAYNE_1.7.md).
3. Start MP:N. The setup window finds the files, then select **Install selected** and **PLAY**.

## Updates

The first row of the setup window shows your version and a **CHECK FOR UPDATE** button. When a new version is out, the row shows **NEW VERSION** with an **UPDATE** button: the app downloads only the parts that changed from [Releases](../../releases) (or the whole APK when that is not possible), checks the result and hands it to the headset's installer. You confirm the installation once, then start MP:N again. The first time, the headset asks you to allow MP:N to install apps.

Version 1.0.4 and older have no update check, so install the newest version once by hand. Install the new version over the old one. Your saves and settings stay in place.

See the [changelog](CHANGELOG.md).

## Privacy

Opening the setup window (version 1.0.5 and newer) downloads one small text file, [`update.json`](update.json), from GitHub. If you select UPDATE, the update is downloaded from GitHub as well. The app has the permission to install apps only for this, and the permission to appear on top (asked once, optional) only to open again by itself after an update. The app adds no identifier, account, settings or gameplay data to that request. As with any web request, GitHub sees the IP address it comes from; see the [GitHub Privacy Statement](https://docs.github.com/site-policy/privacy-policies/github-privacy-statement). Without an internet connection the check is skipped and the game works as usual.

**REPORT A PROBLEM** sends a report to the author only when you select SEND: what you ticked and wrote, the game's log of your last two games (what the game did, the headset model and its system version) and the version of MP:N. It contains no name, account, pictures or sound. The reports go through a Google Apps Script to the author's private e-mail or Google Drive and are used only to fix the game. The setup window looks for problems in the log on your headset; nothing leaves it before SEND.

## Reporting a problem

In the setup window select **REPORT A PROBLEM**, tick what went wrong and select **SEND**. Or open a public [issue](../../issues) and write:

- your headset and the version of MP:N shown in the setup window
- what you did, what happened and what you expected
- the log from your headset: `Download/MaxPayneVR_log.txt`

Please do not post game files or links to them.

## Source code

| Folder | Contents |
| --- | --- |
| `core/` | OpenXR host, hooks, audio, options panel, first-run setup |
| `games/maxpayne/` | Everything specific to Max Payne: stereo rendering, hands, weapons, reloading, holsters, house, menus |
| `launcher/` | The Android setup window (Java) and its manifest |
| `tools/` | `mpn_delta.py`, which makes the small update files |
| `toolchain/` | Script that fetches the Android NDK and the OpenXR loader (macOS) |

**What is not here.** Some parts are private or still in development. They are replaced by small stand-ins so the native library compiles without them: the enemy ragdoll, holding and melee, blood and torn limbs and hit reactions, object physics and throwing, the character and level editors, the in-headset editor window and the PC editor link. With this source, enemies use the game's own death animations, a released object goes straight to the surface below and a thrown weapon returns to its holster. The packaged 3D models, textures and sounds, the signing key and the packaging scripts are not published either, so this source does not produce the release APK by itself. The released APK contains the complete version.

Building the native library (Android NDK r28, CMake 3.22, Ninja, and the [Khronos OpenXR loader 1.1.63](https://repo1.maven.org/maven2/org/khronos/openxr/openxr_loader_for_android/1.1.63/) AAR unpacked into `toolchain/openxr`):

```sh
cmake -S games/maxpayne -B build -G Ninja \
  -DCMAKE_TOOLCHAIN_FILE="$NDK/build/cmake/android.toolchain.cmake" \
  -DANDROID_ABI=arm64-v8a -DANDROID_PLATFORM=android-29 -DANDROID_STL=c++_static \
  -DCMAKE_BUILD_TYPE=RelWithDebInfo \
  -DCMAKE_CXX_FLAGS="-DMPVR_DEV_PACKAGE=1 -DMPVR_RELEASE=1" \
  -DTOOLCHAIN="$PWD/toolchain"
cmake --build build
```

## Credits and licences

- The source code is under the [MIT License](LICENSE). Assets by other authors keep their own licences
- Based on the original **mpvr** project by Gandork vonWowerstein, MIT License: [licence text](licenses/MPVR_LICENSE.txt), [gitlab.com/gandork/mpvr](https://gitlab.com/gandork/mpvr)
- All authors of models, sounds and effects: [CREDITS.txt](CREDITS.txt)

MP:N is free and must stay free. Some of the assets are licensed for non-commercial use only. Please do not sell it.

## Disclaimer

MP:N is not affiliated with, endorsed by or sponsored by Rockstar Games, Take-Two Interactive, Remedy Entertainment or Meta. *Max Payne* is a trademark of its respective owner and is mentioned only to say which game the mod works with. All rights to the original game belong to their owners.

## Česky

**MP:N** je neoficiální fanouškovský VR mod pro Meta Quest, zdarma. Spustí **vaši vlastní kopii** hry *Max Payne Mobile 1.7* (64-bit) ve VR: vlastní ruce, ruční přebíjení, pouzdra na těle a dům Maxe Paynea jako menu.

1. Stáhněte APK ze stránky [Releases](../../releases) a nainstalujte ho přes SideQuest.
2. Zkopírujte APK a OBB své vlastní hry do složky `Download` v headsetu ([návod anglicky](INSTALL_MAX_PAYNE_1.7.md)).
3. Spusťte MP:N, zvolte **Install selected** a pak **PLAY**.

Úplně nahoře v úvodním okně je číslo verze a tlačítko **CHECK FOR UPDATE** (od verze 1.0.5). Když vyjde nová verze, tlačítko **UPDATE** ji stáhne a nainstaluje, instalaci jednou potvrdíte. Nová verze se instaluje přes starou, uložené pozice a nastavení zůstanou. Chybu nahlaste přes [Issues](../../issues) a přiložte `Download/MaxPayneVR_log.txt` z headsetu. Herní soubory nejsou součástí a prosíme, nesdílejte je.
