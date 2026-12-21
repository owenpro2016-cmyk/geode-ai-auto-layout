# AI Auto Layout

Geometry Dash 2.2091 Geode mod for Android64. Version 0.6 introduces the first online Gemini generation path.

## v0.6 initial implementation

- Uses Gemini 3.8 Flash through a separate HTTPS backend.
- Requests exactly three complete gameplay-only layout candidates.
- Keeps the Google API key on the backend as a Cloudflare Worker secret.
- Enforces a daily per-installation quota using a Durable Object (default: 3 successful generation requests).
- Shows the requested Spanish daily-limit message when the mod's own quota is exhausted.
- Provider outages and provider rate limits are reported separately; they are not mislabeled as the user's daily quota.
- The active level is not modified by this generation request.

## Important setup

The backend must be deployed before online generation can work. Follow backend/README.md, add the Gemini key as a Worker secret, deploy, and paste the HTTPS endpoint into the mod setting.

## v0.6 limitations still being completed

This is an initial development build, not yet the first user-test release. The mod currently confirms that three candidates were returned, but the visual preview/playtest picker and explicit insertion-confirmation flow are not yet integrated. Music analysis for the selected level and imported MP3 is also not connected yet. Do not treat a successful network response as proof that the generated layout is editor-ready.

## Release policy

Versions 0.1–0.5 remain foundation milestones and are not for user testing. v0.6 will be considered ready only after preview/playtest, candidate selection, transactional insertion, music analysis, Android64 build and acceptance checks pass.

Never put provider API keys inside this public repository or the .geode package.
