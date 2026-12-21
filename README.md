# AI Auto Layout

A standalone Geode mod project for Geometry Dash 2.2091 (Android arm64).

## Goal

Generate **three complete, independent gameplay-only layouts** from one natural-language request. The player can test all three and choose one. The mod must never silently overwrite the editor level.

The request includes a description, target difficulty, game mode, duration, and music source (selected level or imported MP3).

## Current status

This is the initial Geode integration and HTTPS request scaffold, not yet a finished generator. Still required:
- A deployed AI backend with provider credentials stored server-side.
- Music loading and beat/intensity analysis.
- Structured response parsing and strict validation.
- Three playable previews and user selection.
- Safe insertion of only the selected layout into the editor.

Never put an AI provider API key inside the mod or this public repository.

## Backend contract

The mod sends a JSON request using schema identifier `ai-auto-layout-v1` to a configurable HTTPS endpoint. The backend should return three complete layout objects with stable object IDs, positions, gameplay sections, and beat/timestamp metadata.

## Build

Requires the Geode SDK. GitHub Actions builds the Android64 target using `geode-sdk/build-geode-mod`.
