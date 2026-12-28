# Stick Hero for PS Vita

This is an unofficial port of the Android version of **Stick Hero** (version 1.5, by Ketchapp) to the PlayStation Vita.

It is a wrapper, also known as a "so-loader". The game's original ARM library runs directly on the Vita's processor, while the loader provides the parts of Android that the game expects to find. It is not an emulator or a recompilation.

## Disclaimer

Stick Hero and its artwork, sounds and code belong to Ketchapp and their respective owners. This project is not affiliated with or endorsed by Ketchapp or Sony.

This repository does not contain any game files. You need your own legally obtained copy of the APK. Please do not ask for one in the issues.

The software is provided as is, without warranty. Use it at your own risk.

## Requirements

- A PS Vita running HENkaku or Ensō
- [VitaShell](https://github.com/TheOfficialFloW/VitaShell)
- [kubridge.skprx](https://github.com/bythos14/kubridge/releases)
- `libshacccg.suprx`, which [ShaRKBR33D](https://github.com/Rinnegatamante/ShaRKBR33D) can install for you
- Stick Hero 1.5 APK (package `com.ketchapp.stickhero`)

The APK used during development has this SHA-256:
`b518bb7a5fd8442487d1a5980fca36bc7cf4548e46f443419cf7df757723c644`

Other versions have not been tested and will probably not work.

## Installation

1. Copy `kubridge.skprx` to `ur0:tai/` and add it under `*KERNEL` in `ur0:tai/config.txt`:

   ```
   *KERNEL
   ur0:tai/kubridge.skprx
   ```

2. Reboot the console.
3. Make sure `libshacccg.suprx` is present in `ur0:data/`.
4. Create the folder `ux0:data/stickhero/`.
5. Copy your APK into that folder and rename it to `game.apk`.
6. Open the APK as a ZIP archive, extract `lib/armeabi/libstickhero.so`, and copy it to the same folder.
7. Install `StickHero.vpk` with VitaShell.

The folder should look like this:

```
ux0:data/stickhero/
    game.apk
    libstickhero.so
```

## Controls

The game is in portrait, so hold the Vita sideways with the left stick at the top.

| Input | Action |
|---|---|
| Touch screen | Menus and gameplay |
| Cross or R | Hold to extend the stick |

## Known limitations

- Advertisements, in-app purchases and sharing do nothing.
- The language is fixed to English.
- It has only been tested on one PS Vita. PS TV is untested.

Saves are stored as `save_*` files in the data folder. Keep them if you reinstall.

## What was done

- The game's native library, `libstickhero.so`, is loaded and its imports are connected to Vita functions.
- The Java side of the game is imitated, including save data and text rendering.
- Sounds are decoded and played through a custom audio mixer.
- The portrait picture is rotated to fill the Vita's landscape screen.
- Touch and button controls are mapped to the game.
- vitaGL's viewport left the screen black in this build, so `viewport.c` replaces it with the default GXM viewport.

## What was used

- [soloader-boilerplate](https://github.com/v-atamanenko/soloader-boilerplate) with so_util and FalsoJNI
- The softfp version of [VitaSDK](https://github.com/vitasdk)
- [vitaGL](https://github.com/Rinnegatamante/vitaGL) and vitaShaRK for graphics
- kubridge for loading the library
- stb_truetype for text, dr_libs for audio, and zlib with minizip for reading the APK

## Building

You need Linux on x86_64 with `git`, `make`, `curl`, `python3` and `pip`, plus internet access. From the root of this repository, run:

```bash
bash rebuild/build.sh /path/to/your/game.apk
```

The script downloads VitaSDK and the libraries, applies the patch and builds. Output goes to `work/`. The VPK is at `work/pkg/StickHero.vpk`.

Note that the script also copies your APK into `work/pkg/data/` and uses the game's icon for the VPK. Do not upload those files.

## Credits

This port exists because of other people's work. Thank you to everyone below, and to every contributor listed on each project's GitHub page.

### Loader and port foundation

| Project | Authors | Licence |
|---|---|---|
| [soloader-boilerplate](https://github.com/v-atamanenko/soloader-boilerplate) | Volodymyr Atamanenko ([v-atamanenko](https://github.com/v-atamanenko)), Andy Nguyen ([TheOfficialFloW](https://github.com/TheOfficialFloW)), [Rinnegatamante](https://github.com/Rinnegatamante), [fgsfds](https://github.com/fgsfds), [GrapheneCt](https://github.com/GrapheneCt), Ellie J Turner | MIT |
| [so_util](https://github.com/Rinnegatamante/so_util) | Andy Nguyen (TheOfficialFloW), Rinnegatamante | MIT |
| [FalsoJNI](https://github.com/v-atamanenko/FalsoJNI) | Volodymyr Atamanenko, based on work by TheFloW and Rinnegatamante | MIT |
| [kubridge](https://github.com/bythos14/kubridge) ([original](https://github.com/TheOfficialFloW/kubridge)) | TheFloW, [bythos14](https://github.com/bythos14) | See repository |

### Graphics

| Project | Authors | Licence |
|---|---|---|
| [vitaGL](https://github.com/Rinnegatamante/vitaGL) | Rinnegatamante and contributors | LGPL-3.0 |
| [vitaShaRK](https://github.com/Rinnegatamante/vitaShaRK) | Rinnegatamante. Its README also thanks [frangarcj](https://github.com/frangarcj) for the original vita2d shader compiler code, Bythos for SceShaccCgExt and S1ngyy for the logo | LGPL-3.0 |
| [SceShaccCgExt](https://github.com/bythos14/SceShaccCgExt) | bythos14 | LGPL-2.1 |
| [math-neon](https://github.com/Rinnegatamante/math-neon) | Lachlan Tychsen-Smith, Vita fork by Rinnegatamante | MIT |

### Code included inside those projects

| Code | Authors |
|---|---|
| ETC1 decoder (vitaGL) | Google Inc. (Apache-2.0) |
| ATITC decoder (vitaGL) | cocos2d-x.org and Chukong Technologies (MIT) |
| ETC and EAC decoders from [detex](https://github.com/hglm/detex) (vitaGL) | Harm Hanemaaijer |
| [stb_dxt](https://github.com/nothings/stb) (vitaGL) | Fabian "ryg" Giesen, Sean Barrett and contributors |
| [xxHash](https://github.com/Cyan4973/xxHash) (vitaGL, vitaShaRK) | Yann Collet |
| 6x10 font from [Linux](https://github.com/torvalds/linux/tree/master/lib/fonts) (vitaGL) | Linux kernel authors |
| JNI interface parts from Dalvik (FalsoJNI) | The Android Open Source Project (Apache-2.0) |
| String converter (FalsoJNI) | Jonathan Bennett (Apache-2.0) |
| [time64](https://github.com/schwern/y2038) (boilerplate) | Michael G Schwern (MIT) |
| [SHA-1](https://github.com/B-Con/crypto-algorithms) (boilerplate) | Brad Conte ([B-Con](https://github.com/B-Con)) |

### Toolchain and tools

- [VitaSDK](https://github.com/vitasdk) and its contributors, including the packaged newlib and pthread-embedded
- [taiHEN](https://github.com/yifanlu/taiHEN) by [yifanlu](https://github.com/yifanlu) and contributors
- HENkaku and Ensō by Team Molecule
- [VitaShell](https://github.com/TheOfficialFloW/VitaShell) by TheFloW
- [ShaRKBR33D](https://github.com/Rinnegatamante/ShaRKBR33D) by Rinnegatamante
- [vita-parse-core](https://github.com/xyzz/vita-parse-core) by [xyzz](https://github.com/xyzz), used to read crash dumps
- [Pillow](https://github.com/python-pillow/Pillow) and [CMake](https://github.com/Kitware/CMake), used by the build script

### The original game

Stick Hero is by Ketchapp. It is built on [Cocos2d-x](https://github.com/cocos2d/cocos2d-x) and uses the Clear Sans font by Intel. Both are read from your own copy of the APK.

If you believe your work is used here and you are not credited, or are credited incorrectly, please open an issue and I will fix it.

## Licence

The loader code is released under the MIT licence; see [LICENSE](LICENSE). Third-party components keep their own licences, reproduced in [THIRD_PARTY_LICENSES.txt](THIRD_PARTY_LICENSES.txt). The licences above do not apply to the game.
