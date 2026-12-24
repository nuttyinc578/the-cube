# The Cube Infinite · Spring Update 7.0.0-nightly.3

Build with a friend on another Wi-Fi network. This experimental Windows x64 release includes an online invite system, nearby LAN discovery, the CPE source folder and an interactive CPE command line. [Christmas 6.4.3](https://github.com/nuttyinc578/the-cube/releases/tag/6.4.3) remains the stable release.

## Online co-op

1. Both players open nightly.3. The host chooses an add-on pack, opens their workshop and selects **Multiplayer → Host online**.
2. Select **Copy invitation** and send it privately to one friend. The invite expires after ten minutes of waiting or when the room closes. Anyone with the code can take the guest spot.
3. The guest opens **Multiplayer**, presses **Ctrl+V** and chooses **Join workshop**. Both players can place, rotate, erase and throw parts. Each sees the other player's pointer.
4. The host controls the shared camera, simulation, events, undo and saves. Choose **Leave** to end the session. The host keeps the changes and the guest returns to their own workshop.

GitHub login is optional. Iroh tries a direct encrypted connection and can use [n0's rate-limited public test relays](https://docs.iroh.computer/add-a-relay) when needed. Peers may learn each other's IP addresses. Only invite people you trust. Relay capacity, firewalls and network conditions can affect this preview. Both testers can set `CUBE_RELAY_URL` to the same dedicated HTTPS Iroh relay before launch. There is no public GameLift fleet or matchmaking service.

**Local play** works on a trusted private IPv4 network. **Host LAN** announces the port locally. **Find LAN** listens for up to five seconds and fills the first available address. Enter the host's six-digit PIN or paste their full LAN code. LAN traffic is unencrypted. Windows Firewall may prompt when hosting.

## CPE command line

Open **Open CPE Command Prompt.cmd** or run `cpe --shell` in the game folder. Try `help`, `status`, `verify` and `folder`. To change your own profile, run `unlock`, then `spring 22` and `infinite on`. Restart the game to apply changes. Use `lock` to restore defaults and `exit` to close. One-shot commands such as `cpe --verify` and `cpe -connect "." -cpeloader` also work.

The `cpe` directory includes the original Python package and bridge tools, plus the Infinite solver source. Editing these reference files doesn't recompile the packaged executable.

## Christmas countdown companion

Extract **The-Cube-Beta-Christmas-6.4.3-Countdown-Portable.zip** to a separate empty folder and launch **The Cube Beta Christmas Update.exe**. Its home screen counts down to **December 26, 2026 at 4 PM Eastern (21:00 UTC)**, then shows a holiday greeting. The timer uses the computer's clock and works offline. This companion build omits the optional fallback music. Existing 6.4.3 installations stay unchanged.

## Settings and add-ons

**Settings** controls sound, full screen, 30 or 60 fps, Infinite physics and reduced effects. Frames are composed off screen and presented in a single update. The prologue fades into the home screen. **Reduced effects** starts on and removes drifting petals, spark bursts, biome color changes and vortex stars.

**Add-ons** includes Crystal Orchard, Summer Burst and Tropical Twist. Click the pack, part or event row to cycle choices. Press **8** to select the active shape and **T** during simulation to start an event. To add a pack, choose **Open add-ons folder**, copy in a JSON manifest or a compatible literal Python or Ruby definition, then select **Reload packs**. The loader reads data only. Arbitrary scripts and legacy executable mods are unsupported. The two bundled legacy definitions are examples.

## Play

Choose **The-Cube-Infinite-7.0.0-nightly.3-Setup.exe** or extract **The-Cube-Infinite-Spring-7.0.0-nightly.3-Portable.zip** in full to a new folder. Run **The Cube Infinite.exe**. The downloads are unsigned and Windows may display an unknown-publisher warning. Checksums are in **SHA256SUMS.txt**. The installation is separate from 6.x.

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
