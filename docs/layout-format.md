# Internal layout data contract

This document defines the format the generator and editor pipeline will share. It is a contract, not evidence that AI generation is implemented yet.

## Top-level layout

Each candidate is one complete layout document:

- schema: exact format identifier, currently gd-gameplay-layout-v1.
- variant_id: unique stable identifier for the candidate.
- title: short candidate name.
- duration_ms: positive duration in milliseconds.
- difficulty: requested difficulty label.
- sections: ordered gameplay sections spanning the complete layout.
- objects: gameplay objects belonging to this candidate.
- sync: music timing metadata used to align sections and objects.

The generation response must contain exactly three complete documents. A candidate must never be assembled by mixing fragments from the other two.

## Gameplay section

A section records its start and end time, game mode, intensity, and optional transition metadata. Supported modes: cube, ship, wave, ball, ufo, robot, spider and mixed.

Sections must be ordered, non-overlapping, start at zero and end at the layout duration. Intensity is finite and normalized from 0 to 1.

## Gameplay object

Every object records:
- Stable id for the internal object instance.
- kind: gameplay category (block, platform, spike, portal, orb or pad).
- editor_object_id: positive Geometry Dash object catalogue key used by GameObject::createWithKey.
- x and y as finite floating-point editor coordinates within configured bounds.
- time_ms relative to the beginning of the layout and inside its referenced section.
- section_id linking it to a section.
- Optional finite rotation and scale values within supported bounds.

The first release scope is gameplay-only. Decorative objects are out of scope. The converter rejects IDs that Geometry Dash cannot instantiate.

## Music synchronization

The sync record may contain BPM (20–400), beat-grid offset, beat markers, half-beat markers, drops, pauses and intensity changes. All timestamps use milliseconds and marker arrays must be strictly increasing and inside the layout duration. The backend may estimate these from the selected level song or an imported audio file, but the mod must validate the returned timing data.

## Validation and conversion invariants

1. Exactly three candidates per generation response.
2. Each candidate is a full independent layout.
3. Every object kind belongs to the supported gameplay catalogue.
4. All numeric values are finite; coordinates and timestamps are within configured bounds.
5. Every section reference resolves and each object timestamp lies in that section.
6. Unknown schema versions are rejected, not guessed.
7. Conversion creates detached GameObject instances only; it never inserts them into the user's current level.
8. No object is inserted before explicit selection and confirmation.
