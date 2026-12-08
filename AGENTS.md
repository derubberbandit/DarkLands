# DarkLands — Development Efficiency Guidelines

DarkLands is a personal, noncommercial RPG prototype. Development velocity, experimentation and playable functionality take priority over production-level completeness.

These guidelines supersede conflicting workflow, validation and reporting requirements in the historical project guidance below. The current task defines milestone scope; historical opening-milestone restrictions are not a permanent ban on later requested features.

## Default workflow

Unless explicitly requested otherwise:

- Inspect only the code and assets relevant to the task.
- Reuse existing architecture.
- Implement the simplest maintainable solution that satisfies the stated requirements.
- Avoid speculative abstraction and premature generalization.
- Do not refactor unrelated systems.
- Compile the modified project.
- Perform focused validation of the new functionality and directly affected systems.
- Leave subjective gameplay, animation and audio evaluation to the developer.

## Testing

Do not automatically run the entire project regression suite after every task.

Preserve existing tests, but run only those directly relevant to the changes unless broader testing is explicitly requested or the modification affects shared infrastructure.

Do not create extensive new automated test suites for minor prototype features.

Prioritize tests covering crashes, state corruption, duplicate damage, resource duplication and other consequential failures.

Full regression testing will be performed during designated stabilization milestones.

## Asset work

Do not perform exhaustive inventories of previously audited asset libraries.

Reuse known compatible assets and established retargeting workflows.

Do not spend excessive effort troubleshooting minor visual imperfections.

When an ordinary editor operation would be more efficient manually, provide concise instructions rather than developing custom automation.

## Documentation

Provide a concise completion report covering:

- What was implemented.
- Important files and assets changed.
- How to use and configure the feature.
- Validation performed.
- Known issues or required manual work.

Do not generate redundant source snapshots, extensive file manifests, screenshots, recordings, historical diagnostics or detailed audit reports unless requested or necessary to investigate a problem.

Use existing Git version control for ordinary change tracking and rollback.

## Scope and stopping conditions

Stop when the requested functionality is implemented, compiled and sufficiently validated for prototype use.

Do not expand the assignment to improve unrelated systems.

If an optional feature becomes disproportionately expensive, defer it and report the limitation.

Do not mistake prototype limitations for implementation failures.

The objective is to build a playable game incrementally, not to produce production-ready subsystems in isolation.

---

# DarkLands prototype guidance

## Purpose and scope

Build a personal, noncommercial, single-player UE5 third-person fantasy RPG prototype. The current milestone is a short atmospheric opening: an amnesiac protagonist wakes in a ruined cliffside temple, explores one room, examines one object, and steps outside to see the sea, cliffs, and a forest path.

Keep the playable route approximately 2-3 minutes long. Prioritize readable spaces, atmosphere, camera comfort, and reliable movement. Use Evil Islands as a reference for mood and pacing; create an original layout and writing with placeholder or appropriately licensed assets.

Do not implement combat, inventory, equipment, RPG statistics, crafting, enemies, quests, dialogue trees, multiplayer, procedural worlds, or save systems for this milestone. Do not introduce a general framework to solve a single scene requirement.

## Project facts observed on 2026-12-04

- Project: `C:\UnrealProjects\DarkLands\DarkLands.uproject`.
- Engine association: `5.8`; installed engine reports `5.8.4`.
- Local engine: `C:\Users\krz6d\Epic Games\UE_5.8`.
- Runtime module: `Source/DarkLands`; targets: `DarkLands` and `DarkLandsEditor`.
- Source currently contains only module registration and an empty `ADarkLandsGameModeBase`.
- `Content` has no asset files. There is no existing third-person character, animation set, input asset, or map in this project.
- No project startup map or default game mode is configured. Enhanced Input classes are configured, but gameplay input assets and bindings are absent.
- The installed engine has no `Templates` directory and its `FeaturePacks` directory contains no files. The standard Third Person content must be made available before scene implementation.
- No `.git` directory was found at this project root. Do not assume the separate Codex workspace repository tracks this project.

These are inspection findings, not a permanent desired state. Recheck them before acting and update this section as implementation progresses.

## Minimal implementation order

1. Establish the standard Epic Third Person foundation for the installed engine version. If needed, install its Templates and Feature Packs through the engine installation options. Bring in the base Third Person template and required character, animation, and Enhanced Input assets. Prefer its C++ character/controller foundation; adapt module and class names carefully. Keep the existing DarkLands project identity. Do not recreate locomotion or import optional template variants.
2. Verify movement, mouse look, camera collision, and animation in a plain test space before adding intro logic. Use the existing game-mode class to select the template-derived pawn and the small intro controller as needed.
3. Create one small non-World-Partition map: `Content/DarkLands/Maps/L_OpeningTemple`. Place one PlayerStart inside a single ruined room. A short passage or doorway should hide most of the view until the player reaches a cliff terrace. Continue with a short forest path that clearly ends the prototype.
4. Greybox with simple meshes and collision. Target a room around 12 x 15 metres, a 3-metre-wide exit, and a 30-50-metre outdoor route. Adjust to the template capsule and camera rather than treating these dimensions as fixed. Frame sea and cliffs through the exit; use distant silhouettes for the coast and a few trees for the path. Use a simple water plane and material; no water simulation or large landscape system is needed.
5. Add the small helpers below. Keep the route traversable even when optional text, audio, or fade assets are unset.
6. Add a restrained lighting and ambience pass: dim readable stone interior, warm daylight at the opening, sky and fog for distance, and subtle wind/sea audio if assets are available. Tune exposure so the exterior reveal remains readable. Check performance on the actual machine before changing renderer settings.
7. Set the opening as both editor startup and game default map. Verify the map's game mode selects the intended player pawn. Complete the manual acceptance checks before adding more detail.

## Minimum gameplay helpers

Use three small C++ classes plus one simple optional UMG widget. Extend existing classes if suitable rather than creating duplicate systems.

- `ADarkLandsPlayerController`: own the optional opening fade, short prompt display, and one Interact action. Bind input through the template's Enhanced Input setup. On play, optionally fade from black over roughly 1-2 seconds and display one line such as "Where am I?". Start the pawn standing and use the fade to imply waking; a bespoke lying-to-standing animation is outside this first milestone. Keep the camera and movement available once the fade finishes. Prefer no input lock; any temporary lock must always be released. Use a timer for temporary prompts.
- `ADarkLandsInspectableActor`: one mesh with editable prompt and response text. The controller performs a short camera trace when Interact is pressed, checks player-to-object reach (about 200 cm) and visibility, then calls the actor. A weathered altar or inscription displays one line of text, such as "The stone is worn smooth. Nothing here feels familiar." It grants no item and creates no quest state. A direct typed call is sufficient; do not add an interaction framework or per-frame trace for one object. Show the interaction hint when the player enters a small nearby overlap area and clear it on exit; still validate reach on use.
- `ADarkLandsExteriorRevealTrigger`: a placed actor with a box overlap. Accept only the local controlled player pawn and fire once per play session. Expose one simple event for a short exterior prompt or ambience cue. Mark it fired before calling the event and disable further overlap processing. The reveal itself comes from level composition; keep player camera control. No forced cinematic or new camera system is required.
- `WBP_IntroPrompt` (optional): one text element, reused for waking text, interaction hint/response, and reveal text. C++ supplies text and timing; Blueprint defines layout and appearance. Ensure timed text does not leave a stale interaction hint or erase a newer message.

Use only a few editable properties: fade enabled/duration, text/duration, interaction reach, and reveal event references. Use component overlap events and timers; disable actor Tick unless there is a concrete need. Null optional references must not block exploration.

## C++ and Blueprint boundaries

- Keep reusable behavior, input validation, timers, and one-shot state in C++ under `Source/DarkLands`.
- Preserve template movement, spring arm, camera, skeletal mesh, and animation behavior. Extend it only for a demonstrated intro requirement.
- Use Blueprint subclasses for mesh, material, sound, widget, and text assignment, and simple scene-specific event wiring.
- Keep the Level Blueprint empty if placed actors suffice. At most use it for a small scene-specific audio or presentation hookup, never reusable gameplay rules.
- Add `EnhancedInput` and `UMG` module dependencies only when code uses them. Do not add plugins or gameplay modules speculatively.
- Use Unreal naming and reflection conventions, explicit ownership, and clear editor categories. Prefer readable small classes over managers, subsystems, and broad abstractions.
- Keep new scene assets under `Content/DarkLands/{Maps,Blueprints,UI,Environment,Audio}` as needed. Preserve migrated template dependencies and references.
- Edit `.uasset` and `.umap` through Unreal Editor or supported Unreal tooling. Do not treat them as text files or copy assets without checking dependencies.

## Build and verification

Run the editor build from PowerShell, adjusting the engine path only after checking the project association:

```powershell
& 'C:\Users\krz6d\Epic Games\UE_5.8\Engine\Build\BatchFiles\Build.bat' DarkLandsEditor Win64 Development '-Project=C:\UnrealProjects\DarkLands\DarkLands.uproject' -WaitMutex -NoHotReloadFromIDE
```

Save work and close the editor before a clean rebuild, or validate unchanged source in an isolated copy. Do not force-close the user's editor. An open editor can lock `UnrealEditor-DarkLands.dll`; distinguish this from a compile error. Treat an up-to-date build, a fresh compile/link, a play test, and a packaged build as separate kinds of evidence. Never claim a play test or packaged build based only on compiler success.

The inspected toolchain was MSVC 14.51.36247. UnrealBuildTool warns it is newer than its preferred 14.50.35717. Report that warning separately from errors; do not change the installed toolchain without an actual need.

### Baseline verification on 2026-12-04

- The original project's `DarkLandsEditor Win64 Development` build succeeded with nine build actions, including project C++ compilation, DLL linking, and metadata generation, in approximately 32 seconds. Exit code: 0. This verifies compilation directly in `C:\UnrealProjects\DarkLands`.
- An earlier clean-build attempt encountered the open editor's DLL lock. The user then saved and closed the editor; the final successful build regenerated the affected artifacts. No file-lock blocker remains.
- An isolated clean build also succeeded. All 12 project/source/config files were hash-compared with the original and matched. The temporary validation copy was removed after the original build passed; its log is retained.
- Build output also reported backward-compatible UE 5.6 include order and deprecation warnings from engine headers. No source or renderer configuration was changed to suppress these warnings.
- Final compile/link evidence is in `C:\Users\krz6d\OneDrive\Documents\ChatGPT\DarkLands 2.0\DarkLandsEditor-final-build.log`.
- No Play in Editor, standalone gameplay, cooking, or packaging verification was performed. No opening scene has been implemented yet; the steps above are the implementation plan.

For code changes, build the affected editor target. For scene changes, compile affected Blueprints, inspect the Output Log, and walk the whole route in Play in Editor. Avoid extensive automated infrastructure for this tiny scene; add targeted tests only for meaningful reusable logic or a regression.

### Manual acceptance checks for the future playable scene

- Play starts inside the temple using the expected third-person character.
- Any fade completes, prompts disappear, and movement/look remain usable. Disabling optional presentation still leaves the scene playable.
- The player can look around, walk through the doorway, and reach the terrace and path without collision snags or excessive camera clipping.
- The object reacts only on deliberate interaction within reach and visibility. Repeated use and leaving its hint area behave predictably.
- The reveal fires only for the player, once per play session. Re-entering does not repeat it; restarting play resets it.
- The coastline composition is readable from the actual gameplay camera. The exterior does not remain overexposed after leaving the ruin.
- Collision or natural barriers prevent falling off unfinished edges or becoming stranded. The short path has a clear stopping point.
- No missing assets, Blueprint compile errors, or new gameplay runtime errors appear in the Output Log.

## Working discipline

Inspect current files and applicable instructions before editing. Preserve user changes and project identity. Keep each change focused on the opening milestone. Do not upgrade the engine, refactor unrelated code, purchase assets, or expand the gameplay scope as incidental work.

Do not commit generated `Binaries`, `Intermediate`, `DerivedDataCache`, `Saved`, `.vs`, or generated solution files. Keep source, configuration, intended content assets, and project documentation. Exclude credentials and authentication arguments from saved reports.

When reporting work, state what changed, the exact build target checked, whether an actual compile/link occurred, what was tested in the editor, and any remaining blockers. Keep planned work clearly separate from implemented and verified behavior.
