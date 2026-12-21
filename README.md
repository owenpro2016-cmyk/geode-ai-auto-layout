# AI Auto Layout

Standalone Geode mod project for Geometry Dash 2.2091 (Android arm64).

## Release policy

Versions 0.1–0.5 are development milestones and are **not for user testing**. Version 0.6 is the planned first user-test release with online AI generation, provided its Android64 build and acceptance checks pass.

## Current milestone: v0.3 — Strict validation

The C++ validator now checks:
- Exactly three independent complete candidates and unique variant IDs.
- Supported schema, difficulty, game modes and gameplay object kinds.
- Section ordering, duration coverage, IDs and intensity ranges.
- Finite editor coordinates, timestamps, rotation and scale.
- Object-to-section references and section timestamp membership.
- BPM, beat offsets and strictly increasing music markers.

Editor coordinates use floating-point values so fractional positions are preserved. Standalone regression tests run in CI before the Android64 Geode build.

## Roadmap

- v0.1: project and editor foundation.
- v0.2: typed layout data model.
- v0.3: strict validation.
- v0.4: conversion to Geometry Dash editor objects.
- v0.5: three full previews, playtesting and explicit selection.
- v0.6: online AI generation and music-aware timing.

See [ROADMAP.md](ROADMAP.md), [docs/layout-format.md](docs/layout-format.md), and [docs/acceptance-checklist.md](docs/acceptance-checklist.md).

Never put AI provider API keys inside this public repository or the mod. Credentials belong on the HTTPS backend.
