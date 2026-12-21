# Development roadmap

The first five releases are foundation milestones. **Do not install or test versions 0.1–0.5 as playable builds.** They are internal development stages and may contain incomplete editor integration.

## v0.1 — Project foundation
- Standalone Geode Android64 project.
- Editor entry point and stable project metadata.
- No network generation and no editor-level modification.

## v0.2 — Layout data model
- Typed representation of gameplay objects, sections, timing and game modes.
- Stable internal identifiers and explicit coordinate units.
- Unit-testable core independent from Geode UI.

## v0.3 — Validation layer
- Validate object IDs, coordinates, section ordering and level bounds.
- Reject malformed or unsafe generated data before it can reach the editor.
- Enforce exactly three complete, independent variants.

## v0.4 — Level conversion pipeline
- Convert validated internal layouts to detached Geometry Dash GameObject instances using explicit object catalogue IDs.
- Apply position, rotation and scale.
- Keep conversion separate from editor insertion; never mutate the active level.

## v0.5 — Preview and selection foundation
- Build a separate visual preview node for each complete candidate.
- Keep all three candidate documents independent.
- Support explicit selection and reset selection when a new response is loaded.
- Test candidate validation, indexing and selection behavior.
- Keep preview objects detached from the active editor level.

## v0.6 — Online AI generation
- Connect to a real AI backend over HTTPS.
- Generate three complete layouts from the user's description.
- Add music-aware timing hooks for BPM, beats, drops, pauses and intensity.
- Keep provider credentials on the backend, never in the public mod.
- This is the first version intended for user testing, subject to a successful Android64 build.

## Release rule
A milestone is not considered complete merely because its source files exist. It must pass a build and the milestone's acceptance checks. If v0.6 is not build-verified, it must not be presented as ready to test.
