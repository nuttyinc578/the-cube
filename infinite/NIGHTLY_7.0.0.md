# The Cube Infinite · Spring Update 7.0.0-nightly.2

Build an Infinite workshop together. The Spring Update restores two-player LAN rooms, settings and add-ons. The Windows x64 game now uses C++, Python, Pygame and Pymunk, with a Ruby build step for the Crystal Orchard pack. PyInstaller bundles the runtime.

[Christmas 6.4.3](https://github.com/nuttyinc578/the-cube/releases/tag/6.4.3) remains the stable release.

## Build together

1. Both players launch nightly.2 on the same trusted private IPv4 network. GitHub sign-in is optional.
2. The host chooses a pack in **Add-ons**, opens or builds a workshop, then selects **Multiplayer → Host an Infinite workshop**. Share the room code privately.
3. The guest types or pastes the full code in **Multiplayer** and selects **Join workshop**. Both players can place, rotate, erase and throw parts. Each sees the other player's pointer.
4. The host moves the shared camera, runs or pauses physics, triggers events, undoes edits and saves. Choose **Leave** to end the room. The host keeps the changes and the guest returns to their own workshop.

Rooms support one host and one guest. The connection is direct and unencrypted. Use a trusted LAN. Windows Firewall may prompt when hosting. There is no public matchmaking or relay. Only visible pieces and the selected pack's validated data are sent to the guest.

## Settings and add-ons

**Settings** controls sound, full screen, 30 or 60 fps, Infinite physics and reduced effects. Frames are composed off screen and presented in a single update. The prologue fades into the home screen. **Reduced effects** starts on and removes drifting petals, spark bursts, biome color changes and vortex stars.

**Add-ons** includes Crystal Orchard, Summer Burst and Tropical Twist. Click the pack, part or event row to cycle choices. Press **8** to select the active shape and **T** during simulation to start an event. To add a pack, choose **Open add-ons folder**, copy in a JSON manifest or a compatible literal Python or Ruby definition, then select **Reload packs**. The loader reads data only. Arbitrary scripts and legacy executable mods are unsupported. The two bundled legacy definitions are examples.

## Play

Choose **The-Cube-Infinite-7.0.0-nightly.2-Setup.exe** or extract **The-Cube-Infinite-Spring-7.0.0-nightly.2-Portable.zip** in full to a new folder. Run **The Cube Infinite.exe**. The downloads are unsigned and Windows may display an unknown-publisher warning. Checksums are in **SHA256SUMS.txt**. The installation is separate from 6.x.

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

**Save before exiting.** Back up your workshop before switching versions. This build reads nightly.1 workshops. Saves containing new add-on shapes need nightly.2. There is one shared workshop per Windows user with a previous-save backup. Settings and builds live in `%LOCALAPPDATA%\NuttyInc\The Cube Infinite\7-nightly`. Infinite mode streams the horizontal world. Distant objects suspend and resume on return. A workshop holds up to 12,000 parts. Dense piles can reduce frame rate.

## Accounts and CPELoader

Guest play works offline. Select **GitHub account** to sign in through github.com/login/device. Check the app name before approving. No repository permissions are requested. **Remember this account** is optional and stores a sign-in in Windows Credential Manager. Choose **Sign out and forget** to remove it on this PC. To revoke authorization on GitHub, use GitHub's application settings. Workshop saves stay local when switching accounts.

**CPELoader 3.0** checks the package against a local SHA-256 manifest. This detects changed files and does not authenticate the publisher. Sign-in and custom profiles are disabled if verification fails. Run `cpe --cpeloader --version` or `cpe --verify` from the game folder. Unlock from the home screen to try a local physics preset. Edit `physics.json` in the profile folder to set `springSpeed` from 5 to 32 and `infinite` to true or false. Restart to reload. Lock to return to defaults.

The 6.x campaign and repair tools remain in the Christmas release.
