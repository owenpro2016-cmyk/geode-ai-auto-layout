# AI Auto Layout API

Cloudflare Worker backend for the Geode mod. Gemini credentials stay in Worker secrets and never ship in the mod.

## Setup

1. Install Wrangler and authenticate with your Cloudflare account.
2. Create a Worker project from this folder.
3. Set the Gemini key as a secret: `wrangler secret put GEMINI_API_KEY`.
4. Deploy with `wrangler deploy`.
5. Copy the deployed HTTPS URL into the mod's **Generation service URL** setting.

The Durable Object stores a per-installation daily counter. The default quota is 3 successful generation requests per day; change `DAILY_LIMIT` in `wrangler.toml` if needed. The counter resets at midnight in the Nayarit time zone (America/Bahia_Banderas). Provider errors and invalid model output refund the reservation and are not shown as a daily-quota error.

## API

POST JSON:
```json
{
  "client_id": "stable-installation-id",
  "prompt": "Describe the gameplay...",
  "difficulty": "Insane",
  "mode": "Mixed",
  "duration_seconds": 60,
  "music": { "bpm": 128, "beat_offset_ms": 0, "beat_markers_ms": [0, 469, 938], "half_beat_markers_ms": [234, 703], "drop_markers_ms": [], "pause_markers_ms": [] },
  "audio_mime_type": "audio/mpeg",
  "audio_base64": "..."

}
```

The successful response contains exactly three complete layout documents. A quota exhaustion response uses HTTP 429 and code `DAILY_LIMIT`; the user-facing Spanish message is fixed in the worker.

## Important

- Do not commit `GEMINI_API_KEY`, .env files, or provider credentials.
- A quota is enforced per installation ID, not a verified human account. Reinstalling/clearing local data can create a new ID; stronger account-level enforcement would require a sign-in system.
- This backend accepts optional precomputed music metadata and an optional base64 MP3 (audio/mpeg, maximum 12 MB before encoding). When audio is attached, Gemini receives the audio inline and is instructed to estimate BPM, beat/half-beat markers, drops and pauses from what it hears. The current Android mod uses the MP3 picker for audio input; it also supports a manually entered BPM/offset grid when no audio is attached. Verify the generated beat analysis against the source track before relying on it.
