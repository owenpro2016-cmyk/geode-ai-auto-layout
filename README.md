# AI Auto Layout

Standalone Geode mod project for Geometry Dash 2.2091 (Android arm64).

## Release policy

Versions 0.1–0.5 are development milestones and are **not for user testing**. Version 0.6 is the planned first user-test release with online AI generation, provided its Android64 build and acceptance checks pass.

## Current milestone: v0.4 — Editor object conversion

The project now has a conversion pipeline that:
- Validates a complete layout before conversion.
- Creates detached Geometry Dash GameObject instances from explicit editor object IDs.
- Applies floating-point position, rotation and scale.
- Retains created objects in a Cocos array for preview/selection code.
- Rejects unsupported object IDs and clears partial results on conversion failure.

The converter does **not** add objects to LevelEditorLayer, alter the current level, or save anything. Insertion and the three-candidate preview remain later milestones.

## Roadmap

- v0.1: project and editor foundation.
- v0.2: typed layout data model.
- v0.3: strict validation.
- v0.4: conversion to detached Geometry Dash editor objects.
- v0.5: three full previews, playtesting and explicit selection.
- v0.6: online AI generation and music-aware timing.

See ROADMAP.md, docs/layout-format.md, and docs/acceptance-checklist.md.

Never put AI provider API keys inside this public repository or the mod. Credentials belong on the HTTPS backend.
