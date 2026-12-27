# Per-game scripting support

## Scope

ArcadeDuck's per-game Properties window should expose a **Scripts** page for every arcade database entry. Script configuration belongs to the selected game's stable set ID and must never be global.

## User-facing behavior

- Add multiple local script files to a game's profile.
- Enable/disable and remove each entry independently.
- Persist the ordered script list and enabled state across restarts.
- Show missing-file and load/runtime errors beside the affected entry.
- Load only the selected game's enabled scripts when that game starts; unload callbacks and script state when it stops or the game changes.
- Games with no configured scripts must retain their current behavior.

## Runtime architecture

The UI and persistence layer are not sufficient: scripts must be hosted by an embedded interpreter and connected to the active emulation session.

The runtime integration must provide:
- An owned script context per active game session.
- A documented capability API, with hardware-specific features exposed only when supported.
- Explicit lifecycle hooks (session start, frame/tick, input/events, session stop).
- Bounded execution and error isolation so a bad script cannot deadlock the emulation thread.
- Cleanup of callbacks, timers, and references on stop/restart/game switch.
- No implicit access to arbitrary host files, processes, or network resources.

## Compatibility

The Scripts page is available for every game in the ArcadeDuck database. This does **not** imply that every API or script is portable across all arcade hardware. The UI should display the active machine's supported capabilities and scripts should declare/check their required API version/capabilities.

## First integration test: Ghoul Panic

Use the user's `noflash - ghou panic.lua` as the first real-world test. Confirm the script's memory addresses against the actual loaded address space and validate:
1. Script loads only for Ghoul Panic.
2. The guarded write is applied at the intended time.
3. The game boots, accepts credits/inputs, and plays normally.
4. Flash suppression works without removing other visual effects.
5. The script is unloaded cleanly when leaving the game.

## Delivery gates

1. Per-game Scripts page and persistent management UI.
2. Embedded interpreter and lifecycle integration.
3. Documented scripting API and safety limits.
4. Ghoul Panic integration test.
5. Regression/build validation on supported platforms.

Do not advertise the feature as operational until gates 1–4 are implemented and tested.