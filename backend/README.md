# AI Auto Layout API

Cloudflare Worker backend for the Geode mod. Gemini credentials stay in Worker secrets and never ship in the mod.

## Setup

1. Install Wrangler and authenticate with your Cloudflare account.
2. Create a Worker project from this folder.
3. Set the Gemini key as a secret: `wrangler secret put GEMINI_API_KEY`.
4. Deploy with `wrangler deploy`.
5. Copy the deployed HTTPS URL into the mod's **Generation service URL** setting.

The Durable Object stores a per-installation daily counter. The default quota is 3 successful generation attempts per day; change `DAILY_LIMIT` in `wrangler.toml` if needed. The counter uses the UTC calendar day. Provider errors refund the reservation and are not shown as a daily-quota error.

## API

POST JSON:
```json
{
  "client_id": "stable-installation-id",
  "prompt": "Describe the gameplay...",
  "difficulty": "Insane",
  "mode": "Mixed",
  "duration_seconds": 60,
  "music": null
}
```

The successful response contains exactly three complete layout documents. A quota exhaustion response uses HTTP 429 and code `DAILY_LIMIT`; the user-facing Spanish message is fixed in the worker.

## Important

- Do not commit `GEMINI_API_KEY`, .env files, or provider credentials.
- A quota is enforced per installation ID, not a verified human account. Reinstalling/clearing local data can create a new ID; stronger account-level enforcement would require a sign-in system.
- This backend currently accepts optional precomputed music metadata. Audio-file picking and real audio analysis are a separate unfinished part of v0.6.
