export interface Env {
  GEMINI_API_KEY: string;
  DAILY_LIMIT?: string;
  QUOTAS: DurableObjectNamespace;
}

export class DailyQuota {
  constructor(private state: DurableObjectState) {}

  async fetch(request: Request): Promise<Response> {
    const url = new URL(request.url);
    if (url.pathname === "/refund" && request.method === "POST") {
      return this.state.blockConcurrencyWhile(async () => {
        const today = mexicoDayKey();
        const record = await this.state.storage.get<{ day: string; count: number }>("usage");
        if (record?.day === today && record.count > 0) {
          await this.state.storage.put("usage", { day: today, count: record.count - 1 });
        }
        return Response.json({ refunded: true });
      });
    }
    if (url.pathname !== "/consume" || request.method !== "POST") {
      return new Response("Not found", { status: 404 });
    }
    const { limit } = await request.json() as { limit: number };
    return this.state.blockConcurrencyWhile(async () => {
      const today = mexicoDayKey();
      const record = await this.state.storage.get<{ day: string; count: number }>("usage");
      const count = record?.day === today ? record.count : 0;
      if (count >= limit) {
        return Response.json({ allowed: false, used: count, limit });
      }
      const next = count + 1;
      await this.state.storage.put("usage", { day: today, count: next });
      return Response.json({ allowed: true, used: next, limit });
    });
  }

}

function mexicoDayKey(): string {
  const parts = new Intl.DateTimeFormat("en-CA", {
    timeZone: "America/Bahia_Banderas",
    year: "numeric",
    month: "2-digit",
    day: "2-digit"
  }).formatToParts(new Date());
  const part = (type: string) => parts.find(item => item.type === type)?.value || "00";
  return `${part("year")}-${part("month")}-${part("day")}`;
}

const cors = {
  "Access-Control-Allow-Origin": "*",
  "Access-Control-Allow-Methods": "POST, OPTIONS",
  "Access-Control-Allow-Headers": "Content-Type",
  "Content-Type": "application/json; charset=utf-8",
};

const schema = {
  type: "object",
  properties: {
    request_id: { type: "string" },
    variants: {
      type: "array",
      minItems: 3,
      maxItems: 3,
      items: {
        type: "object",
        properties: {
          schema: { type: "string", enum: ["gd-gameplay-layout-v1"] },
          variant_id: { type: "string" },
          title: { type: "string" },
          duration_ms: { type: "integer" },
          difficulty: { type: "string", enum: ["Easy", "Normal", "Hard", "Harder", "Insane", "EasyDemon", "MediumDemon", "HardDemon", "InsaneDemon", "ExtremeDemon"] },
          sections: {
            type: "array",
            items: {
              type: "object",
              properties: {
                id: { type: "string" }, start_ms: { type: "integer" }, end_ms: { type: "integer" },
                mode: { type: "string", enum: ["Cube", "Ship", "Wave", "Ball", "UFO", "Robot", "Spider", "Mixed"] },
                intensity: { type: "number" }
              },
              required: ["id", "start_ms", "end_ms", "mode", "intensity"]
            }
          },
          objects: {
            type: "array",
            items: {
              type: "object",
              properties: {
                id: { type: "string" },
                kind: { type: "string", enum: ["Block", "Platform", "Spike", "Portal", "Orb", "Pad"] },
                editor_object_id: { type: "integer" },
                x: { type: "number" }, y: { type: "number" }, time_ms: { type: "integer" },
                section_id: { type: "string" }, rotation_degrees: { type: "number" }, scale: { type: "number" }
              },
              required: ["id", "kind", "editor_object_id", "x", "y", "time_ms", "section_id", "rotation_degrees", "scale"]
            }
          },
          sync: {
            type: "object",
            properties: {
              bpm: { type: "number" }, beat_offset_ms: { type: "integer" },
              beat_markers_ms: { type: "array", items: { type: "integer" } },
              half_beat_markers_ms: { type: "array", items: { type: "integer" } },
              drop_markers_ms: { type: "array", items: { type: "integer" } },
              pause_markers_ms: { type: "array", items: { type: "integer" } }
            },
            required: ["beat_offset_ms", "beat_markers_ms", "half_beat_markers_ms", "drop_markers_ms", "pause_markers_ms"]
          }
        },
        required: ["schema", "variant_id", "title", "duration_ms", "difficulty", "sections", "objects", "sync"]
      }
    }
  },
  required: ["request_id", "variants"]
};

function json(data: unknown, status = 200): Response {
  return new Response(JSON.stringify(data), { status, headers: cors });
}

export default {
  async fetch(request: Request, env: Env): Promise<Response> {
    if (request.method === "OPTIONS") return new Response(null, { headers: cors });
    const requestUrl = new URL(request.url);
    if (request.method === "GET" && requestUrl.pathname === "/health") {
      return json({ ok: true, service: "AI Auto Layout API", model: "gemini-3.8-flash", api: "Interactions API", test: true });
    }
    if (request.method !== "POST") return json({ ok: false, message: "Método no permitido." }, 405);

    let body: { client_id?: string; prompt?: string; difficulty?: string; mode?: string; duration_seconds?: number; music?: unknown; audio_base64?: string; audio_mime_type?: string };
    try { body = await request.json(); } catch { return json({ ok: false, message: "Solicitud inválida." }, 400); }

    const clientId = (body.client_id || "").trim();
    const prompt = (body.prompt || "").trim();
    if (!/^[a-zA-Z0-9_-]{16,80}$/.test(clientId) || !prompt || prompt.length > 1200) {
      return json({ ok: false, message: "Falta una descripción válida para generar." }, 400);
    }
    if (body.audio_base64 && (body.audio_mime_type !== "audio/mpeg" || body.audio_base64.length > 16_777_216)) {
      return json({ ok: false, code: "AUDIO_INVALID", message: "El MP3 no es válido o supera el límite de 12 MB." }, 400);
    }
    const duration = Math.max(15, Math.min(180, Number(body.duration_seconds) || 60));
    const limit = Math.max(1, Math.min(20, Number(env.DAILY_LIMIT) || 3));
    const id = env.QUOTAS.idFromName(clientId);
    const stub = env.QUOTAS.get(id);
    const quotaResponse = await stub.fetch("https://quota.local/consume", {
      method: "POST", body: JSON.stringify({ limit })
    });
    const quota = await quotaResponse.json<{ allowed: boolean; used: number; limit: number }>();
    if (!quota.allowed) {
      return json({ ok: false, code: "DAILY_LIMIT", message: "Tu límite diario de layouts se ha acabado. Espera al día siguiente.", limit: quota.limit, used: quota.used }, 429);
    }

    const systemPrompt = `Eres un diseñador experto de niveles de Geometry Dash. Devuelve EXACTAMENTE tres layouts completos e independientes, solo gameplay: bloques, plataformas, pinchos, portales, orbes y pads. Nada decorativo. Crea patrones jugables, con espacio suficiente entre obstáculos, transiciones comprensibles y progresión coherente. Usa únicamente IDs estándar válidos de objetos de gameplay; no inventes IDs ni uses decoración, triggers, textos, monedas o efectos. Ordena los objetos por time_ms y usa posiciones X no decrecientes a medida que avanza el nivel. Las secciones deben ser contiguas, ordenadas, sin huecos ni solapamientos, empezar en 0 y terminar exactamente en duration_ms. Cada objeto debe pertenecer a una sección y su timestamp debe estar dentro de ella. Los tres layouts deben diferir en patrones y distribución, no solo en el nombre. Todos los números deben ser finitos y estar dentro de rango. Responde únicamente con JSON válido según el esquema.`;

    const userPrompt = {
      description: prompt,
      requested_difficulty: body.difficulty || "Insane",
      requested_mode: body.mode || "Mixed",
      duration_seconds: duration,
      manual_music_metadata: body.music || null,
      audio_attached: Boolean(body.audio_base64),
      requirements: body.audio_base64
        ? "Escucha y analiza el MP3 adjunto: estima BPM, offset, beats, half-beats, drops y pausas audibles. Usa ese análisis real para sincronizar los tres layouts. No inventes eventos que no se escuchen."
        : "Usa la cuadrícula BPM/beat metadata si se proporcionó. Si no hay audio, no inventes BPM, drops ni pausas; deja marcadores vacíos."
    };

    let upstream: Response;
    try {
      const input: any[] = [
        { type: "text", text: JSON.stringify(userPrompt) }
      ];
      if (body.audio_base64) {
        input.push({
          type: "audio",
          data: body.audio_base64,
          mime_type: "audio/mp3"
        });
      }
      upstream = await fetch("https://generativelanguage.googleapis.com/v1beta/interactions", {
        method: "POST",
        headers: {
          "Content-Type": "application/json",
          "x-goog-api-key": env.GEMINI_API_KEY
        },
        body: JSON.stringify({
          model: "gemini-3.8-flash",
          system_instruction: systemPrompt,
          input,
          response_format: { type: "text", mime_type: "application/json", schema },
          generation_config: {
            temperature: 0.75,
            max_output_tokens: 16000
          }
        })
      });
    } catch {
      await stub.fetch("https://quota.local/refund", { method: "POST" });
      return json({ ok: false, code: "AI_UNAVAILABLE", message: "El servicio de IA no está disponible ahora. Inténtalo más tarde." }, 503);
    }

    if (!upstream.ok) {
      await stub.fetch("https://quota.local/refund", { method: "POST" });
      const errorText = await upstream.text();
      let providerMessage = "Google no proporcionó detalles.";
      try {
        const providerError = JSON.parse(errorText);
        providerMessage = providerError?.error?.message || providerMessage;
      } catch {}
      providerMessage = String(providerMessage).replace(/[\\r\\n]+/g, " ").slice(0, 260);
      if (upstream.status === 429) {
        return json({ ok: false, code: "AI_BUSY", message: `Gemini está ocupado (HTTP 429). ${providerMessage}` }, 503);
      }
      console.error("Gemini request failed", upstream.status, providerMessage);
      return json({ ok: false, code: "AI_ERROR", message: `Gemini rechazó la solicitud (HTTP ${upstream.status}). ${providerMessage}` }, 502);
    }

    try {
      const result: any = await upstream.json();
      const responseText = typeof result.output_text === "string"
        ? result.output_text
        : Array.isArray(result.steps)
          ? result.steps
              .filter((step: any) => step.type === "model_output" && Array.isArray(step.content))
              .flatMap((step: any) => step.content)
              .filter((item: any) => item.type === "text" && typeof item.text === "string")
              .map((item: any) => item.text)
              .join("\n")
          : "";
      const generated = JSON.parse(responseText || "{}");
      if (!Array.isArray(generated.variants) || generated.variants.length !== 3) throw new Error("expected exactly three variants");
      generated.request_id = generated.request_id || crypto.randomUUID();

      const modes = new Set(["Cube", "Ship", "Wave", "Ball", "UFO", "Robot", "Spider", "Mixed"]);
      const kinds = new Set(["Block", "Platform", "Spike", "Portal", "Orb", "Pad"]);
      const difficulties = new Set(["Easy", "Normal", "Hard", "Harder", "Insane", "EasyDemon", "MediumDemon", "HardDemon", "InsaneDemon", "ExtremeDemon"]);
      const variantIds = new Set<string>();
      const signatures = new Set<string>();

      for (const layout of generated.variants) {
        if (layout.schema !== "gd-gameplay-layout-v1" || typeof layout.variant_id !== "string" || !layout.variant_id || variantIds.has(layout.variant_id)) throw new Error("invalid or duplicate variant id");
        variantIds.add(layout.variant_id);
        if (!layout.title || !difficulties.has(layout.difficulty) || layout.duration_ms !== duration * 1000) throw new Error("invalid layout metadata");
        if (!Array.isArray(layout.sections) || layout.sections.length < 1 || layout.sections.length > 24) throw new Error("invalid sections");
        if (!Array.isArray(layout.objects) || layout.objects.length < 10 || layout.objects.length > 2500) throw new Error("invalid object count");

        let expectedStart = 0;
        const sectionMap = new Map<string, any>();
        for (const section of layout.sections) {
          if (!section.id || sectionMap.has(section.id) || !modes.has(section.mode) ||
              !Number.isInteger(section.start_ms) || !Number.isInteger(section.end_ms) ||
              section.start_ms !== expectedStart || section.end_ms <= section.start_ms ||
              !Number.isFinite(section.intensity) || section.intensity < 0 || section.intensity > 1) {
            throw new Error("sections must be contiguous, ordered and valid");
          }
          sectionMap.set(section.id, section);
          expectedStart = section.end_ms;
        }
        if (expectedStart !== layout.duration_ms) throw new Error("sections do not cover the full duration");

        const objectIds = new Set<string>();
        const signatureParts: string[] = [];
        const timeOrdered = [...layout.objects].sort((a: any, b: any) => a.time_ms - b.time_ms);
        let previousX = -1;
        for (const object of timeOrdered) {
          if (object.x < previousX) throw new Error("objects must advance along the editor timeline");
          previousX = object.x;
        }
        for (const object of layout.objects) {
          const section = sectionMap.get(object.section_id);
          if (!object.id || objectIds.has(object.id) || !kinds.has(object.kind) ||
              !Number.isInteger(object.editor_object_id) || object.editor_object_id < 1 || object.editor_object_id > 50000 ||
              !Number.isFinite(object.x) || !Number.isFinite(object.y) ||
              object.x < 0 || object.x > 100000 || object.y < -1000 || object.y > 10000 ||
              !Number.isInteger(object.time_ms) || object.time_ms < 0 || object.time_ms > layout.duration_ms ||
              !section || object.time_ms < section.start_ms || object.time_ms > section.end_ms ||
              !Number.isFinite(object.rotation_degrees) || Math.abs(object.rotation_degrees) > 36000 ||
              !Number.isFinite(object.scale) || object.scale < 0.1 || object.scale > 4) {
            throw new Error("invalid gameplay object or section reference");
          }
          objectIds.add(object.id);
          signatureParts.push(`${object.editor_object_id}:${Math.round(object.x)}:${Math.round(object.y)}`);
        }

        const sync = layout.sync;
        if (!sync || !Number.isInteger(sync.beat_offset_ms) ||
            Math.abs(sync.beat_offset_ms) > layout.duration_ms) throw new Error("invalid music sync data");
        if (sync.bpm !== undefined && (!Number.isFinite(sync.bpm) || sync.bpm < 20 || sync.bpm > 400)) throw new Error("invalid bpm");
        for (const key of ["beat_markers_ms", "half_beat_markers_ms", "drop_markers_ms", "pause_markers_ms"]) {
          const markers = sync[key];
          if (!Array.isArray(markers)) throw new Error("missing sync markers");
          let previous = -1;
          for (const marker of markers) {
            if (!Number.isInteger(marker) || marker < 0 || marker > layout.duration_ms || marker <= previous) throw new Error("invalid sync marker order");
            previous = marker;
          }
        }
        signatures.add(signatureParts.join("|"));
      }

      if (signatures.size !== 3) throw new Error("the three candidates must have different gameplay");
      return json({ ok: true, remaining: Math.max(0, limit - quota.used), data: generated });
    } catch {
      await stub.fetch("https://quota.local/refund", { method: "POST" });
      return json({ ok: false, code: "INVALID_AI_OUTPUT", message: "La IA devolvió layouts incompletos o inválidos. No se insertó nada; inténtalo otra vez." }, 502);
    }
  }
};
