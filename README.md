# Manhunt2.PluginMH2-Enhanced

An extended fork of **PluginMH2** for Manhunt 2 (PC): firearm executions, 60 FPS patch,
first person mode, decal fixes, a normal resizable window, an optional Debug Menu and
more, all installable with a graphical setup.

Based on [ermaccer/Manhunt2.PluginMH2](https://github.com/ermaccer/Manhunt2.PluginMH2).

## Install

1. Download `PluginMH2-Setup.exe`.
2. Run it and select your Manhunt 2 folder (the one with `Manhunt2.exe`).
3. Tick the features you want and press **Install**.

The installer backs up existing files, adds the **Ultimate ASI Loader** (`dinput8.dll`)
if needed, writes a commented `PluginMH2.ini`, and can remove everything again.

**Manual:** copy `PluginMH2.asi` and `PluginMH2.ini` into the game folder next to an
ASI loader, then start the game.

**Silent:**

```bat
PluginMH2-Setup.exe --install "C:\Path\To\Manhunt 2"
PluginMH2-Setup.exe --uninstall "C:\Path\To\Manhunt 2"
```

## Features

- 60 FPS patch, clean headshots, all firearm execution levels
- Decal fixes, camera pitch fix and execution blood decals (from mh2Patch)
- First person mode with a temporary 360° camera
- Windowed mode: normal resizable window with minimise / maximise / close
- Optional **Debug Menu** (press **F1** in game)
- Legal screen skip, rats restored, camera shake / execution camera toggles
- Adjustable FOV and streaming memory

All options live in `PluginMH2.ini`; the file is commented and safe to edit while the
game is closed.

## Building

Requires Visual Studio 2022 with **Desktop development with C++** and the .NET Framework
`csc.exe`. From the repo root:

```powershell
powershell -NoProfile -ExecutionPolicy Bypass -File .\build.ps1
```

Outputs: `build\Release\PluginMH2.asi`, `build\PluginMH2-Setup.exe`, and a portable
`build\package\`. The project is 32-bit (`x86`) only.

## Credits

- **ermaccer**: original [PluginMH2](https://github.com/ermaccer/Manhunt2.PluginMH2)
  and the [Manhunt 2 Debug Menu](https://github.com/ermaccer/Manhunt2.DebugMenu)
- **sor3nt**: original PluginMH2
- **MAJEST1C_R3**: [mh2Patch](https://github.com/majesticR3/mh2Patch) camera pitch and
  execution decal fixes
- **ThirteenAG**: [Ultimate ASI Loader](https://github.com/ThirteenAG/Ultimate-ASI-Loader)
- **Rockstar Games**: Manhunt 2

Manhunt 2 is a trademark of Rockstar Games. This project is unofficial and not affiliated
with Rockstar Games.
