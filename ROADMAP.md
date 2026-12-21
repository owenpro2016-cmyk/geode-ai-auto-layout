# Development roadmap

The first five releases are foundation milestones. Do not install or test versions 0.1–0.5 as playable builds.

## v0.1–0.5 — Foundation
- Project and editor entry point.
- Typed layout data model.
- Strict validation and regression tests.
- Detached Geometry Dash object conversion.
- Three-candidate selection foundation and detached preview builder.

## v0.6 — Online generation and preview workflow
- [x] Gemini 3.8 Flash backend scaffold using structured JSON output.
- [x] Backend-only provider secret; no key embedded in the mod.
- [x] Server-side daily per-installation quota and friendly Spanish limit message.
- [x] Geode client sends the user's description and generation settings over HTTPS.
- [ ] Parse generated JSON into the typed C++ layout model and run the complete validator.
- [ ] Integrate three visual candidate previews and candidate selection into the editor UI.
- [ ] Add isolated playtesting of each candidate.
- [ ] Insert only the selected candidate after explicit confirmation, preserving existing content.
- [ ] Analyze selected-level audio and imported MP3 for BPM, beats, drops and pauses.
- [ ] Verify Android64 build and all acceptance checks.

## Release rule
A milestone is not complete merely because its source files exist. It must pass a build and its acceptance checks. v0.6 is not ready for user testing until all required checks pass.
