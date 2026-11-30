# Loading Screen Pro

A modular Unreal Engine 5.8 loading-screen plugin for Win64. Supports early packaged startup, blocking map travel, existing sublevel streaming, and manual runtime overlays. The plugin uses supported Engine APIs; it does not patch the Engine or require a custom GameInstance.

## Installation

Copy `LoadingScreenPro` to `<Project>/Plugins/LoadingScreenPro`, regenerate project files if needed, and build the Editor target. Enable **Loading Screen Pro**, **Windows Movie Player**, and **Windows Media Player**. Restart the editor after installing or recompiling modules. Runtime modules have no dependency on the host project's C++ module.

Open **Window > Loading Screen**. The dockable dashboard exposes initial and automatic transition settings, a media browser, preview, validation, packaging repair and Save Settings.

## Initial loading screen setup

1. Put your media under `<Project>/Content/Movies`, for example `Content/Movies/Startup/Welcome.png`.
2. Enable Initial Loading Screen, choose Image or Video, and browse to the file. Selecting an external file offers an explicit copy confirmation; existing files are not overwritten.
3. Choose minimum display time, loop/skip behavior, background, fit, alignment, loading text and indicator.
4. Select **Validate**, then **Save Settings**. Save writes the settings to `Config/DefaultGame.ini`. Early startup reads that same reflected settings section directly, without constructing gameplay UObjects. Changes saved through Project Settings also apply; no duplicate startup section or extra dashboard save is required. Legacy native-only profiles are supported when the reflected section is absent.
5. Package and launch the EXE. PIE does not execute the packaged startup lifecycle.

Stored paths are relative to Movies, such as `Startup/Welcome.png`. Absolute paths, traversal and unsupported extensions are rejected. PNG, JPG, JPEG and BMP are decoded once into a Slate brush. MP4 works with Windows MoviePlayer for startup/blocking loads. MP4 and MOV use Media Framework for normal runtime overlays. UE 5.8 Windows MoviePlayer hard-codes the .mp4 extension, so MOV cannot play through that startup/blocking backend and uses a fallback with a warning. Extension checks are case-insensitive. **MP4 using H.264 is recommended for the widest Unreal Engine platform compatibility.** MOV is accepted without rejecting the file; the validator warns about this startup/backend limitation and codec availability.

The image preview uses the real Slate widget. Video preview displays overlay placement; validate decoding in a standalone or packaged application.

## Distinct lifecycles

- The OS/platform splash belongs to executable/platform startup, before this plugin can render.
- The initial Unreal screen starts at the supported `PreLoadingScreen` phase after loading/rendering infrastructure is available. It reads native INI values without gameplay UObjects.
- Map loading screens use MoviePlayer and Slate across blocking travel; normal viewport animation may stall in PIE.
- Manual and asynchronous streaming screens use a viewport Slate overlay. Runtime videos use Media Framework while the game thread continues to run.

## Blueprint nodes

All nine nodes are in **Loading Screen Pro**. `Loading Screen` is an `FLoadingScreenRequest` struct; use **Split Struct Pin** or **Make Loading Screen Request** for individual settings.

| Node | Behavior |
| --- | --- |
| Show Loading Screen | Shows a runtime image, video or plain overlay; returns false if already active or no viewport exists. |
| Hide Loading Screen | Requests closure after the minimum time; cannot interrupt an owned map/streaming operation. |
| Is Loading Screen Visible | Queries this GameInstance's active screen. |
| Set Next Loading Screen | Sets a one-shot override consumed by the next map transition in this GameInstance. |
| Open Level With Loading Screen | Validates a long package name, sets the next request, and initiates normal OpenLevel. Its bool means requested, not travel completed. |
| Stream Level With Loading Screen | Latent load/unload for an existing sublevel, with visibility and optional blocking load. |
| Stream Levels With Loading Screen | Latent batch load/unload using the same internal streaming service. |
| Set Loading Screen Progress | Displays caller-measured 0-1 progress in a nonblocking overlay. It does not measure engine map-loading progress. |
| Set Loading Screen Text | Updates the nonblocking overlay's localized text. |

Latent nodes resume their valid continuation after completion and screen closure, with a Success bool. If the callback is destroyed or explicitly cancelled, the screen retains rollback coverage until the previous sublevel requests are restored, without retaining a stale Blueprint output reference. Targets already transitioning for another request are rejected before changing them. Missing/duplicate sublevels fail before changing level requests. Simultaneous screens/streaming operations are rejected rather than stacked. Each operation has a generation lease so a stale latent action cannot close a newer screen.

## Examples

**Open level:** Make Loading Screen Request (Image, `Travel/Apartment.png`, minimum 2 seconds) -> Open Level With Loading Screen (`/Game/Maps/ApartmentA`). Include the destination map in your cook. Alternatively, Set Next Loading Screen -> Unreal's normal Open Level. Enable Automatically Show During Map Changes to apply the transition defaults to normal map changes without adding nodes.

**Level streaming:** In a world with configured sublevels, Stream Level With Loading Screen (`ApartmentInterior`, Should Load=true, Make Visible=true). For a batch, load `[TowerA, Furnishings]` and unload `[TowerB]`. Check Success after the latent continuation. The batch does not create streaming instances or implement World Partition/Data Layers.

**Manual:** Show Loading Screen -> start asynchronous work -> update text/progress from real completion callbacks -> Hide Loading Screen. Suitable for matchmaking, scene preparation, asset initialization and configurators. Manual Show does not start a network connection, perform asset loading or infer their completion. Pair Show with Hide; optional maximum time can also end a manual screen.

## Timing, input and cleanup

Minimum display time defaults to 2 seconds. A fast operation stays covered until the minimum expires. A slow operation stays covered until safe to reveal. Skip/maximum time never abort a blocking load or reveal a partially loaded world. Wait Until Loading Completes is necessarily enforced for blocking operations, even if its preference is unchecked.

Automatic map and streaming completion is tied to the underlying operation. A non-auto startup screen has a safety bound of 60 seconds if no maximum was specified, because gameplay cannot issue manual completion during startup. Maximum time is clamped to at least the minimum for MoviePlayer. A streaming timeout requests restoration of the previous sublevel state and keeps coverage until restoration completes; it is not an unsafe hard kill of IO.

Block Input consumes overlay mouse/keyboard input and balances the first local controller's ignore-move/ignore-look state, restoring its cursor and prior Slate focus. Skippable overlays receive pointer input and keyboard focus even when Block Input is disabled; gameplay movement/look are not blocked in that mode. Runtime skip requests are subject to the same minimum/operation safety. The implementation is designed for one local viewport; split-screen and VR need separate integration/testing.

Closing releases viewport widgets, media playback/sound, strong UObject references, dynamic brushes, tickers and delegates. No forced garbage collection. Tick work exists only while a runtime screen is active. Images are limited to 64 MiB compressed and 8192 pixels per dimension; use appropriately sized loading artwork.

## Packaging

The validator checks media type/path/existence, Movies directory, per-file staging configuration, and required plugins. With Unreal's normal movie staging enabled, raw files in Movies are staged as loose NonUFS files. Video backends require loose media. If packaging excludes movies, **Fix Packaging Settings** previews a proposed Movies NonUFS directory entry and requires confirmation before saving. It preserves Pak, IoStore and unrelated packaging flags.

Do not assume that a valid extension proves a usable codec. Test actual media on target machines. Include all travel and sublevel maps in Packaging > Maps to Cook. The plugin's validation maps and original generated fixtures live in this host project's `Content/LoadingScreenProValidation` and `Content/Movies/LoadingScreenProValidation`; they are optional test content, not runtime dependencies of the plugin.

## Architecture

- **LoadingScreenProPreload** (`RuntimeNoCommandlet`, `PreLoadingScreen`): native display data/config, portable path checks, shared Slate image/indicator widget and MoviePlayer presenter. No gameplay settings UObject access at startup.
- **LoadingScreenProRuntime** (`Runtime`, `Default`): reflected request/settings, GameInstance subsystem, state machine, Blueprint library, latent streaming and viewport/Media Framework presenter.
- **LoadingScreenProEditor** (`Editor`, `Default`): ToolMenus and dock tab, property editor, file browser, validation/repair and opt-in validation map commandlet. Guards commandlets from UI initialization. Not part of packaged runtime targets.

Declarations live in public/private headers; CPP files implement them. MoviePlayer and viewport services share display/path/widget code, while owning their different lifecycles separately. The Engine owns registered latent actions; that ownership transfer is the reason for `new` at latent-action registration.

## Build and Shipping testing

See [AUDIT_REPORT.md](AUDIT_REPORT.md) for the October 6 production audit, fixes and remaining manual checks, and `Validation/RESULTS.md` for current and historical evidence. `Scripts/Validate.ps1` provides reproducible compile, editor/standalone automation and Development/Shipping package commands. Use the installed UE 5.8 toolchain and a writable build-cache/log location. Close an editor holding the plugin DLLs before rebuilding.

The normal editor automation filter is `LoadingScreenPro.Core.+LoadingScreenPro.Editor.`; standalone/Development uses `LoadingScreenPro.Runtime.`. The separate opt-in `LoadingScreenPro.QA.ExitWhileVisible` and `LoadingScreenPro.QA.EditorExitWhileVisible` tests intentionally close their game/editor processes. Do not select the blanket `LoadingScreenPro.` filter for an editor session you want to keep open. The scripts and fixture scenarios are for this validation host; adapt the project/target names and supply the test maps when using them elsewhere.

Startup must be tested in the packaged EXE, including Shipping. Check image/video, disabled, missing media and invalid extension, and test on the target GPU/decoder configuration. Development automation is excluded from Shipping. Shipping launch/render evidence is separate from Development automation.

## Troubleshooting and limitations

- No startup in PIE is expected. Use packaged EXE or standalone game mode.
- A fallback black screen with Loading... means validation/decode failed; inspect `LogLoadingScreenPro` in Development logs. Missing media does not cancel the underlying loading operation.
- OpenLevel expects `/Game/...` long package names, not disk paths or short ambiguous map names.
- Normal viewport video requires a ticking game thread. Use the integrated map/blocking-stream nodes for blocking work.
- Image fit supports Fit/Fill/Stretch/Original Size and Center/Top/Bottom. Runtime video uses the same layout; startup/blocking video sizing is governed by UE's MoviePlayer backend (letterboxed by default).
- Do not run another plugin that also owns MoviePlayer at the same time. A busy/unavailable MoviePlayer logs a warning; a viewport fallback cannot animate through a blocked game thread.
- This version targets Win64 and UE 5.8. Other engine versions/platforms are unverified. No claim of console, multiplayer seamless travel, World Partition, VR, or arbitrary codec support.
- Maximum timeout does not guarantee cancellation of a stalled engine/OS load. Safety takes precedence over revealing an incomplete world.
- Background audio/tips/playlists, Asset Manager progress callbacks, World Partition/Data Layers and platform-specific presenters are appropriate future extensions. None are simulated in V1.


