# The Cube Infinite · Spring Update 7.0.0-nightly.1

The Cube Beta fractures. The Catastrophic Rift opens a portal into the Universe Crystal Vault. On the other side, cherry blossoms drift over Bloomfield Valley.

This is the first experimental Windows x64 build of the C++ rewrite. [Christmas 6.4.3](https://github.com/nuttyinc578/the-cube/releases/tag/6.4.3) remains the stable release.

## Play

Choose **The-Cube-Infinite-7.0.0-nightly.1-Setup.exe** or extract **The-Cube-Infinite-Spring-7.0.0-nightly.1-Portable.zip** in full to a new folder. Run **The Cube Infinite.exe**. The downloads are unsigned and Windows may display an unknown-publisher warning. Checksums are in **SHA256SUMS.txt**. The installation is separate from 6.x.

1. Select **Build mode**. Press **6** for a spring pad and place it below an orb. Add a ramp with **5**, then press **R** to rotate the next piece.
2. Press **Space** to run CPE 3.0 at 120 physics steps per second. Drag and throw a cube. Press **G** for zero gravity, reverse gravity, then normal gravity.
3. Press **I** to enable **CPE Infinite 1.0-nightly**. Press **V** to open a three-second crystal vortex. Point at a flying piece and press **F** to follow it across districts. **Home** returns to the first valley.

| Keys | Action |
| --- | --- |
| B / Space | Edit on the grid / run or pause |
| 1–7 | Cube, orb, beam, platform, ramp, spring, eraser |
| C / R | Cycle colors / rotate the next part by 22.5 degrees |
| Right-click / Ctrl+Z / Ctrl+Y | Erase / undo / redo |
| E / Q | Blast away from the cursor / pull toward it |
| A and D / Shift | Travel in Infinite mode / travel faster |
| Ctrl+S / Ctrl+L | Save or load the local workshop |
| Esc / H / M / F11 | Pause menu / controls / sound / full screen |

**Save before exiting.** There is one shared workshop per Windows user with a previous-save backup. Settings and builds live in `%LOCALAPPDATA%\NuttyInc\The Cube Infinite\7-nightly`. Infinite mode streams the horizontal world. Distant objects suspend and resume on return. A workshop holds up to 12,000 parts. Dense piles can reduce frame rate.

## Accounts and CPELoader

Guest play works offline. Select **GitHub account** to sign in through github.com/login/device. Check the app name before approving. No repository permissions are requested. **Remember this account** is optional and stores a sign-in in Windows Credential Manager. Choose **Sign out and forget** to remove it on this PC. To revoke authorization on GitHub, use GitHub's application settings. Workshop saves stay local when switching accounts.

**CPELoader 3.0** checks the package against a local SHA-256 manifest. This detects changed files and does not authenticate the publisher. Sign-in and custom profiles are disabled if verification fails. Run `cpe --cpeloader --version` or `cpe --verify` from the game folder. Unlock from the home screen to try a local physics preset. Edit `physics.json` in the profile folder to set `springSpeed` from 5 to 32 and `infinite` to true or false. Restart to reload. Lock to return to defaults.

This nightly focuses on the single-player sandbox. Multiplayer, legacy add-ons, the 6.x repair system, and the previous campaign stay in the separate 6.x game. The new C++ simulation uses Box2D 2.4.1, with nlohmann/json 3.12.0 for data. Licenses are bundled.
