# Milestone acceptance checklist

- [x] v0.1: Android64 project metadata and editor entry point are in place.
- [x] v0.1: opening the editor does not send network requests or change the level.
- [x] v0.2: data model represents all required gameplay modes, sections, objects and sync metadata.
- [x] v0.2: three candidates can be represented independently.
- [x] v0.3: malformed IDs, invalid numbers, bad references and out-of-bounds data are rejected by the validator.
- [x] v0.3: validator regression tests and Android64 build pass in CI.
- [x] v0.4: detached Geometry Dash objects compile and are created without insertion into the current level.
- [ ] v0.5: preview node can render each of three complete candidate layouts independently.
- [x] v0.5: candidate selection is explicit, bounds-checked and reset when a new set is loaded.
- [ ] v0.5: user-facing preview/playtest interface is integrated with a generation response.
- [ ] v0.5: insertion requires confirmation and does not silently replace existing content.
- [ ] v0.6: real AI backend returns three valid full layouts.
- [ ] v0.6: music-aware timing works with selected-level audio and imported MP3.
- [ ] v0.6: Android64 build artifact is produced and verified before asking the user to test.
