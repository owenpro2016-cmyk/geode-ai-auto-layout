# AI Auto Layout

Geometry Dash 2.2091 Geode mod for Android64. Version 0.6 connects Gemini 3.8 Flash to an editor-side candidate workflow.

## Implemented in the current v0.6 development build

- Gemini 3.8 Flash through a separate HTTPS backend.
- Exactly three independent gameplay-only candidate layouts per successful request.
- Provider API key stays on the backend as a Cloudflare Worker secret.
- Server-side daily quota stored in a Durable Object; default is 3 generation requests per local Nayarit calendar day.
- Friendly quota message: "Tu límite diario de layouts se ha acabado. Espera al día siguiente."
- Provider errors are reported separately and do not consume the daily quota.
- Generated JSON is parsed into the typed C++ layout model and validated before it can be previewed.
- Detached previews of the three candidates with previous/next navigation and a moving visual timeline marker (not a physics playtest).
- Optional manual BPM and beat offset settings generate a beat/half-beat grid for Gemini to follow.
- MP3 picker sends up to 12 MB of selected audio to Gemini for BPM, beat, drop and pause analysis. On Android, use the MP3 button to select the song file; the LEVEL button clears the override. Platforms with a supported level-song path can use the current level track automatically.
- Candidate preview checks that Geometry Dash can instantiate each object's ID and that its actual object type matches the requested gameplay category.
- Insertion requires a second explicit confirmation, preserves existing level objects, creates a single undo entry, and removes partial batches if the editor cannot create every requested object.

## Backend setup

The backend must be deployed before online generation works. Follow backend/README.md, set the Gemini key with the Wrangler secret command, deploy, and paste the HTTPS Worker URL into the mod's Generation service URL setting.

## Remaining v0.6 acceptance work

- Real isolated gameplay playtesting of each candidate (the current preview is visual, not a physics simulation).
- Runtime verification of audio-analysis quality and automatic selected-level song access on Android (manual MP3 selection is available).
- Full Android64 build verification and runtime testing on the target game version.

Do not treat the current development build as a completed release until those checks pass. The generated layout does not modify the active level until the user confirms insertion.

Never put provider API keys inside this public repository or the .geode package.
