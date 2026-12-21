# AI Auto Layout

Standalone Geode mod project for Geometry Dash 2.2091 (Android arm64).

## Release policy

Versions 0.1–0.5 are development milestones and are **not for user testing**. Version 0.6 is the planned first user-test release with online AI generation, provided its Android64 build and acceptance checks pass.

## Current milestone: v0.5 — Preview and candidate selection foundation

The project now includes:
- A validated preview-selection session that stores exactly three independent, complete candidates.
- Separate candidate access and explicit selection; loading a new set clears any previous selection.
- A visual preview-node builder that creates detached Geometry Dash objects and scales them to a preview viewport.
- Preview objects are added only to a temporary Cocos node, never to LevelEditorLayer or the active level.
- Regression tests for candidate count, independent access, selection, invalid responses and reset behavior.

This milestone is the preview/selection foundation. The live generator and user-facing generation flow are planned for v0.6, when real AI generation becomes available. No development build from v0.1–v0.5 should be installed for gameplay testing.

## Roadmap

- v0.1: project and editor foundation.
- v0.2: typed layout data model.
- v0.3: strict validation.
- v0.4: conversion to detached Geometry Dash editor objects.
- v0.5: three full previews and explicit candidate selection foundation.
- v0.6: online AI generation and music-aware timing.

See ROADMAP.md, docs/layout-format.md, and docs/acceptance-checklist.md.

Never put AI provider API keys inside this public repository or the mod. Credentials belong on the HTTPS backend.
