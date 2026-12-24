# The Cube Infinite · Spring Update 7.0.0-nightly.6

This Windows x64 preview includes two applications. Launch **The Cube Infinite.exe** to play, or **The Cube Infinite Studios.exe** to create local projects. Keep the whole package together.

**New in nightly.6** · Open **Studios → Add-ons → Script editor** to create timed physics events and test them before saving. Use this build of both apps to see the complete event.

## Infinite Mode

Choose **Settings → Infinite Mode** and review the compatibility warning. The game checks for 2 GB of RAM, 20 GB free on the install drive, an Intel CPU and integrated, Intel UHD or NVIDIA graphics. Unknown devices need a manual check. You can cancel or continue. The warning is advisory.

Press **B** to build. Try **L** and click an open spot to place a buggy. Press **Space** to run it, then **W** to drive forward, reverse or coast. Point at the buggy and press **F** to follow. The first valley starts flat. Travel with **A** and **D** to reach new hills.

* **9** places a wheel. Use **K** and click two parts within 3 m for a pivoting axle.
* **J** connects two parts with a string up to 12 m long. At least one part must be movable. Press **Esc** to cancel a connection or right-click to remove it.
* **U** cycles through water levels up to 8 m and back to dry land. The Water Physics Engine (WPE) applies buoyancy, drag and current. Try a light part and a dense part together.

## The Cube Infinite Studios

The installer offers a **desktop shortcut** with **F2**. Clear the F2 option if you use that key for Rename. The portable ZIP includes the same editor. Run the Studios executable directly after extracting the ZIP.

Sign in with GitHub through The Cube Beta and choose **Continue to editor**. A remembered account is checked again on launch. Guest play remains available in the game. Projects stay on this PC and each category has eight slots. Click the project name to edit it. Saving into a used slot requires a second click.

* **Themes** changes the sky, horizon, grass and water colors.
* **Terrain** controls the seed, hill height, spacing, water level and current. Use the arrows to move the preview. Drag to sculpt individual points and right-click to return a point to its generated height. Each world can have up to 512 edited points.
* **Add-ons** creates a shape and event using the Cube Addon Engine. In the game, choose **Add-ons → Reload packs** and select your pack. Press **8** for the shape and **T** for its event.
* **Maps** opens the build tools. Choose **Copy save** to edit a copy of a game save. Press **Esc** to return to the editor and **Save map** to keep your work. The game save stays intact.

In The Cube Infinite, choose **Load save → Local projects**. Click the type button to cycle between map, theme and terrain. Choose the slot and click its name to load it. Press **Ctrl+Z** to undo.

### Script an add-on

Choose a shape and open **Script editor**. The example creates eight parts in low gravity, then reverses the wind and adds five more.

    spawn 8
    wind 450
    gravity 0.5
    wait 3
    wind -650
    spawn 5
    gravity 1
    wait 4

**Check** reports the first error by line. **Apply and run** tests the draft in a separate world. **Stop preview** ends the test. **Cancel** discards the current text edits. Use **Save and equip** to keep the script with the add-on. To return to a preset, clear the text and apply.

In The Cube Infinite, import the saved add-on or reload and select it under **Add-ons**. Start the simulation with **Space** from Build mode and press **T**. The host triggers events in co-op.

Use one command per line. Text after # is a comment. Each stage starts together and lasts for the number of seconds on its **wait** line (1–30). A final stage without wait lasts six seconds. Wind (−2400 to 2400) and gravity (−2 to 3 times normal) carry over to the next stage. **spawn** takes a positive whole number and adds that many copies of the selected part once. Each script allows 32 parts total, 16 stages, 30 seconds and 2,048 ASCII characters. Commands cannot access files or run external programs.

### Import a Studio project

In **The Cube Infinite**, choose **Import project** on the main menu and select a Studio JSON file. You can also use **Load save → Import Studio project**, press **Ctrl+O** or drop the file onto the main menu or solo workshop. To share a project, click **Open folder** in Studios and send the saved JSON from your slot.

Maps replace the current scene, themes and terrain apply to the current world, and add-ons equip for the session. Use **Ctrl+Z** to undo a world change. Imports are limited to 4 MB and disabled during co-op. Load your project before hosting a room.

## Online co-op

1. Both players open nightly.6. The host chooses an add-on pack, opens their workshop and selects **Multiplayer → Host online**.
2. Select **Copy invitation** and send it privately to one friend. The invite expires after ten minutes of waiting or when the room closes. Anyone with the code can take the guest spot.
3. The guest opens **Multiplayer**, presses **Ctrl+V** and chooses **Join workshop**. Both players can place, rotate, erase and throw parts. Each sees the other player's pointer.
4. The host controls the shared camera, simulation, events, undo and saves. Choose **Leave** to end the session. The host keeps the changes and the guest returns to their own workshop.

GitHub login is optional. Iroh tries a direct encrypted connection and can use [n0's rate-limited public test relays](https://docs.iroh.computer/add-a-relay) when needed. Peers may learn each other's IP addresses. Only invite people you trust. Relay capacity, firewalls and network conditions can affect this preview. Both testers can set `CUBE_RELAY_URL` to the same dedicated HTTPS Iroh relay before launch. There is no public GameLift fleet or matchmaking service.

**Local play** works on a trusted private IPv4 network. **Host LAN** announces the port locally. **Find LAN** listens for up to five seconds and fills the first available address. Enter the host's six-digit PIN or paste their full LAN code. LAN traffic is unencrypted. Windows Firewall may prompt when hosting.

## CPE command line

Open **Open CPE Command Prompt.cmd** or run `cpe --shell` in the game folder. Try `help`, `status`, `verify` and `folder`. To change your own profile, run `unlock`, then `spring 22` and `infinite on`. Restart the game to apply changes. Use `lock` to restore defaults and `exit` to close. One-shot commands such as `cpe --verify` and `cpe -connect "." -cpeloader` also work.

The `cpe` directory includes the original Python package and bridge tools, plus the Infinite solver source. Editing these reference files doesn't recompile the packaged executable.

## Settings and add-ons

**Settings** controls sound, full screen, 30 or 60 fps, Infinite physics and reduced effects. Frames are composed off screen and presented in a single update. The prologue fades into the home screen. **Reduced effects** starts on and removes drifting petals, spark bursts, biome color changes and vortex stars.

**Add-ons** includes Crystal Orchard, Summer Burst and Tropical Twist. Click the pack, part or event row to cycle choices. Press **8** to select the active shape and **T** during simulation to start an event. To add a pack, choose **Open add-ons folder**, copy in a JSON manifest or a compatible literal Python or Ruby definition, then select **Reload packs**. The loader reads data only. Arbitrary scripts and legacy executable mods are unsupported. The two bundled legacy definitions are examples.

## Play

Choose **The-Cube-Infinite-7.0.0-nightly.6-Setup.exe** or extract **The-Cube-Infinite-Spring-7.0.0-nightly.6-Portable.zip** in full to a new folder. Run **The Cube Infinite.exe**. The downloads are unsigned and Windows may display an unknown-publisher warning. Checksums are in **SHA256SUMS.txt**. The installation is separate from 6.x.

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
