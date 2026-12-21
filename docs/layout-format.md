# Internal layout data contract

This document defines the format the generator and editor pipeline will share. It is a contract, not evidence that AI generation is implemented yet.

## Top-level layout

Each candidate is one complete layout document:

- `schema`: exact format identifier, currently `gd-gameplay-layout-v1`.
- `variant_id`: unique stable identifier for the candidate.
- `title`: short candidate name.
- `duration_ms`: positive duration in milliseconds.
- `difficulty`: requested difficulty label.
- `sections`: ordered gameplay sections spanning the complete layout.
- `objects`: gameplay objects belonging to this candidate.
- `sync`: music timing metadata used to align sections and objects.

The generation response must contain exactly three complete documents. A candidate must never be assembled by mixing fragments from the other two.

## Gameplay section

A section records its start and end time, game mode, intensity, and optional transition metadata. Supported modes: cube, ship, wave, ball, ufo, robot, spider and mixed.

Sections must be ordered, non-overlapping unless an explicit transition rule allows overlap, and contained within the layout duration.

## Gameplay object

Every object records:

- Stable `object_id` from the supported Geometry Dash object catalogue.
- `x` and `y` in editor coordinates.
- `time_ms` relative to the beginning of the layout.
- `section_id` linking it to a section.
- Optional `rotation` and `scale` only where the target object supports them.

The first release scope is gameplay-only: blocks, platforms, spikes, portals, orbs and pads. Decorative objects are out of scope.

## Music synchronization

The sync record may contain BPM, beat-grid offset, beat markers, half-beat markers, drops, pauses and intensity changes. All timestamps use milliseconds. The backend may estimate these from the selected level song or an imported audio file, but the mod must validate the returned timing data.

## Validation invariants

1. Exactly three candidates per generation response.
2. Each candidate is a full independent layout.
3. Every object ID belongs to the supported catalogue.
4. All numeric values are finite; coordinates and timestamps are within configured bounds.
5. Every section reference resolves.
6. No object is silently inserted into the user's current level before explicit selection and confirmation.
7. Unknown schema versions are rejected, not guessed.
