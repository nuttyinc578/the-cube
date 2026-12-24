# The Cube Infinite · 7.0.0-nightly.6

This is the **Spring Update** preview branch. [Download the Windows prerelease](https://github.com/nuttyinc578/the-cube/releases/tag/7.0.0-nightly.6) or read the [controls and release notes](infinite/NIGHTLY_7.0.0.md).

Enable **Settings → Infinite Mode** for endless hills, wheels, axles, strings and water physics. Use the separate **The Cube Infinite Studios** desktop app to build maps, themes, terrain and add-ons with a linked GitHub account. In **The Cube Infinite**, choose **Import project** on the main menu, press **Ctrl+O** or drop a Studio JSON file into the game. Project file import is exclusive to the game. In **Studios → Add-ons → Script editor**, preview timed physics events with `spawn`, `wind`, `gravity` and `wait`. [Download Super Nova](https://nuttyinc578.github.io/the-cube/Super-Nova.json) and import it in the game to try the example.

The [Spring sandbox](infinite/) combines C++17 with Python, Pygame, Pymunk and Ruby. Choose **Multiplayer → Host online**, copy the invitation and send it to one friend. They can paste it with Ctrl+V from a different network. For nearby workshops, use **Find LAN**. The CPE source folder and `cpe --shell` ship with both downloads.

### Build the preview

Use PowerShell 7 on Windows x64 from a clean checkout. Activate a dedicated Python 3.15.2 or 3.15.3 environment. Put Ruby 3.3 on PATH and install Inno Setup 6 or 7 for the installer. The build script verifies LLVM-MinGW and nlohmann/json, compiles the C++ library and loader, generates the Ruby pack and uses PyInstaller for the game and Studios.

```powershell
python -m pip install --only-binary=:all: -r requirements-nightly.txt
python -m pip install --only-binary=:all: -r infinite/requirements-online.txt
./infinite/Build.ps1
```

Add `-SkipInstaller` to build only the portable version. Downloads appear in `build/spring6-download` and rendered frames in `build/spring6-preview`. The release job also checks setup consent, refuses occupied directories, runs the installed build and tests uninstall.

### Inside the Spring Update

- [app.py](infinite/app.py) handles Pygame input and presents a complete frame at a time. [room.py](infinite/room.py) connects two players on a LAN or through [Iroh online rooms](infinite/online.py).
- [world.hpp](infinite/world.hpp) and [physics.py](infinite/physics.py) run CPE 3.0 at 120 Hz. C++ streams active parts and applies forces. Pymunk resolves contacts.
- [studio_app.py](infinite/studio_app.py) starts the standalone editor. [studios.hpp](infinite/studios.hpp) validates project files before import.
- [spring.rb](infinite/spring.rb) compiles Crystal Orchard shapes and weather for the [add-on loader](infinite/addons.hpp). Players can use the generated pack without installing Ruby.
- [game.hpp](infinite/game.hpp) handles editing, saved workshops, controls and sound. [art.hpp](infinite/art.hpp) and [screens.hpp](infinite/screens.hpp) draw the spring world and animated prologue.
- [account.hpp](infinite/account.hpp) implements [GitHub device authorization](https://docs.github.com/en/apps/oauth-apps/building-oauth-apps/authorizing-oauth-apps#device-flow) with optional [Windows Credential Manager storage](https://learn.microsoft.com/en-us/windows/win32/api/wincred/nf-wincred-credwritew). The smoke tests use simulated responses and leave real accounts alone.
- [loader.hpp](infinite/loader.hpp) and [cli.cpp](infinite/cli.cpp) implement CPELoader 3.0 and its local profile controls.

---

# The Cube Beta 6.4.3 — Christmas Workshop

**[Download the stable Windows release](https://github.com/nuttyinc578/the-cube/releases/tag/6.4.3)** · [Release notes](RELEASE_NOTES_6.4.3.md) · [Website](https://nuttyinc578.github.io/the-cube/)

**Spring preview** · [The Cube Infinite 7.0.0-nightly.6](https://github.com/nuttyinc578/the-cube/releases/tag/7.0.0-nightly.6) includes Infinite Mode, online co-op and the standalone Studios editor. [Browse the preview source and build instructions](https://github.com/nuttyinc578/the-cube/tree/7.0.0-nightly.6). Install this preview in its own folder.

Drop shapes into a snowy physics sandbox, throw them across the workshop, and tap **E** to trigger Snow Globe, Gift Shower or Sleigh Breeze. Play solo or with friends on a local network. The theme gallery remembers your choice across eight built-in themes.

Take the Sky Key from **Security ???**, hold **E** in the game and bring the DVD back to the computer. Browse the archive with the arrow keys and look for the Special Player ending after the credits. GitHub sign-in is optional. Press **G** during loading to start it, or play as a guest.

[![CPE release](https://img.shields.io/github/v/release/nuttyinc578/CPE-OPEN-source?style=for-the-badge&label=CPE)](https://github.com/nuttyinc578/CPE-OPEN-source/releases/latest)
[![CPE status](https://github.com/nuttyinc578/CPE-OPEN-source/actions/workflows/build.yml/badge.svg)](https://github.com/nuttyinc578/CPE-OPEN-source/actions/workflows/build.yml)

[![Build The Cube Beta for Windows](https://github.com/nuttyinc578/the-cube/actions/workflows/build-nightly.yml/badge.svg?branch=main)](https://github.com/nuttyinc578/the-cube/actions/workflows/build-nightly.yml)
[![Download stable 6.4.3](https://img.shields.io/badge/Download-6.4.3_Stable-ff7a18?style=for-the-badge&logo=windows)](https://github.com/nuttyinc578/the-cube/releases/tag/6.4.3)
[![Theme Store](https://github.com/nuttyinc578/the-cube/actions/workflows/themes.yml/badge.svg?branch=main)](https://github.com/nuttyinc578/the-cube/actions/workflows/themes.yml)
[![Download themes](https://img.shields.io/badge/nightly.link-download_themes-7c3aed?style=for-the-badge)](https://nightly.link/nuttyinc578/the-cube/workflows/themes/main/The-Cube-Beta-Themes.zip)

> [!CAUTION]
> **The Cube Beta 5.0 is no longer supported.** It no longer receives bug fixes, compatibility updates, security updates, or technical support. Upgrade to stable 6.4.3.

The Cube Beta is an interactive physics sandbox powered by the Cube Physics Engine (CPE) and Integrated Particle Engine (IPE). Version 6.4.0 adds an animated Halloween world and a mysterious **SECURITY ???** door. It opens the full-screen Broken Lands terminal: log in to the abandoned computer, run `OG.exe -list`, and recover a supported historical version with `OG.exe -6.3.0`, `OG.exe -6.2.2`, or `OG.exe -5.1`.

## CPELoader v2

The Christmas update includes a standalone `cpe.exe`. Open **Open CPE Command Prompt.cmd** in the game folder and run `cpe -connect "C:\Games\The Cube Beta" -LOCK -cpeloader`. Omit `-LOCK` for read-only status. Run `cpe -cpeloader --v` (or `--version`) to show the bundled loader version without connecting to a game folder. Relocking keeps existing file-modification warnings. See [command and Fast CPE documentation](CPELOADER_V2.md).

To open the recovery screen, run `cpe --cpeloader -cpe/repair -cpeloader/repair`. Close the game first. Repair asks before replacing files, backs up originals and preserves saves and lock state. Missing loader files produce a clear `CPELOADER_MISSING` message. See the recovery documentation before restoring a modified game.

For console-only full-game recovery, run `cpe --cpeloader --connect -fullgame/repair --no-gui`. A bare `--connect` selects the folder containing `cpe.exe`; you can also supply a quoted game-folder path. This restores bundled game files, including bundled themes and add-ons, while preserving saves, settings, extra custom files and lock state.

CPELoader starts locked and blocks engine flashing. Press **Ctrl+A** in the game
to open its warning screen; **Y** unlocks the Python, Node.js, and Ruby components
and resets the game. **Shift+N** cancels. Unlocked loading pauses at **50%** until
you press **Enter**. Changed managed files trigger a warning along the bottom.
In-game version updates are blocked while unlocked; update using the external
installer, which relocks the loader. Runtime settings, caches, backups, and
installer uninstall metadata are excluded from integrity comparisons.

This is an application-level lock, not an OS security boundary. Anyone who can
edit the loader code or state can bypass it. The verified developer shortcut in
the theme store is now **Ctrl+Shift+D** so it does not conflict with Ctrl+A.

OG recovery is deliberately backup-first. Portable releases download into staging, ZIP paths are checked, SHA-256 file manifests are written, and a full restore point is created under `backup/og` before replacement is offered. The old 6.2.1 nightly is shown as unavailable because its GitHub Actions artifact expired.

NuttyMod is isolated under `addons/nuttymod` and is not scanned during a normal launch. Its Permanent Install rewrite is disabled, while the Halloween security door remains built directly into the main game.

## Download

- [Windows installer](https://github.com/nuttyinc578/the-cube/releases/download/6.4.3/The-Cube-Beta-6.4.3-Setup.exe)
- [Portable ZIP](https://github.com/nuttyinc578/the-cube/releases/download/6.4.3/The-Cube-Beta-Christmas-6.4.3-Portable.zip)
- [SHA-256 checksums](https://github.com/nuttyinc578/the-cube/releases/download/6.4.3/SHA256SUMS.txt)

Use a new, empty folder. For the portable version, extract the entire ZIP and run **The Cube Beta Christmas Update.exe**. Keep your existing installations and saves separate. The installer asks for acceptance of the MIT License. Windows may warn that the downloads are unsigned.

## Run from source

Use Python 3.15.2 or 3.15.3 in a dedicated virtual environment. Ruby is needed for Ruby add-ons and their tests.

```powershell
python -m pip install --only-binary=:all: -r requirements-nightly.txt
.\tools\Get-FallMusic.ps1
python the_cube_beta_summer.py
```

## Build and verify on Windows

Install Inno Setup 6 or 7, then run the following commands from a clean checkout with the dependencies above. The build runs the game tests and writes the installer, portable ZIP, release notes and checksums to `build/nightly-download`. Use a disposable Windows environment for the installer test.

```powershell
python tools/Build-Nightly.py
python tools/Verify-NightlyInstaller.py
python tools/Verify-NightlyArtifacts.py
```

## Theme Store

- [Download all verified themes with nightly.link](https://nightly.link/nuttyinc578/the-cube/workflows/themes/main/The-Cube-Beta-Themes.zip).
- To install, drop a matching `.py` manifest and `.jar` asset pack into the in-game Theme Store, then click **Verify & Reload** and **Install Dropped Pair**.
- To publish, click **Publish Theme**. With Git and an authenticated GitHub CLI, the game creates `themes/<theme-id>/`, writes its README and badge, pushes a branch in your fork, and opens a pull request.
- Every theme install, uninstall, mode change, and GitHub OG download writes a restore snapshot under `backup/themes`.

> [!WARNING]
> A theme can rewrite the whole game experience configuration, including menus, loading visuals, colors, layout, and CPE presentation. Python theme manifests are parsed only as literal data and never executed. Theme JARs are treated only as asset archives and cannot contain classes or scripts.

## Developer and OG modes

Click **Verify & Reload** successfully three times, then press **Ctrl+Shift+D** within 45 seconds. Developer Mode includes an **OG / Legacy Versions** menu that loads the actual releases from [`nuttyinc578/the-cube`](https://github.com/nuttyinc578/the-cube/releases). It downloads the real historical EXE, MSI/CAB, Python, ZIP, or source assets into `legacy-versions/<tag>`, records their SHA-256 hashes, creates a backup, and launches the selected installer or application. The Christmas 5.1 release is included. Version 5.0 and earlier remain unsupported and show an extra warning.

## Add-ons

Drop Python (`.py`) or Ruby (`.rb`) add-ons into the `addons` folder. See `addons/README.md` for the supported hooks and examples.

## License and music

The game source is licensed under the [MIT License](LICENSE). “Halloween Music” by Sound4Stock and the fallback Fall Edition track are licensed third-party content; details are in [THIRD_PARTY_NOTICES.txt](THIRD_PARTY_NOTICES.txt). The exact Halloween track is downloaded from its official Pixabay page on first launch and is not distributed as a standalone asset.
