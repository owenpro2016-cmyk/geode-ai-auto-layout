# Development roadmap

Versions 0.1–0.5 are foundation milestones and are not for user testing.

## v0.6 — Gemini generation and editor workflow
- [x] Gemini 3.8 Flash backend with structured JSON output.
- [x] Provider secret kept on the backend.
- [x] Server-side daily quota with a Nayarit-local day reset and friendly Spanish message.
- [x] Geode client sends generation requests over HTTPS.
- [x] Parse generated JSON into the typed C++ layout model.
- [x] Run strict C++ validation before preview or insertion.
- [x] Show three detached visual candidate previews and allow navigation.
- [x] Verify each Geometry Dash object ID instantiates and matches its gameplay category.
- [x] Require explicit insertion confirmation.
- [x] Insert the selected candidate as one undoable batch without silently replacing existing content; roll back partial batches.
- [ ] Isolated physics playtesting of each candidate.
- [ ] Analyze the selected level song and imported MP3 for BPM, beats, drops and pauses.
- [ ] Complete Android64 build and runtime acceptance tests.

## Release rule
A milestone is not complete merely because source files exist. v0.6 is not ready for user testing until every remaining acceptance item passes.
