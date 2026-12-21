export interface Env {
  GEMINI_API_KEY: string;
  DAILY_LIMIT?: string;
  QUOTAS: DurableObjectNamespace;
}

export class DailyQuota {
  constructor(private state: DurableObjectState) {}

  async fetch(request: Request): Promise<Response> {
    const url = new URL(request.url);
    if (url.pathname !== "/consume" || request.method !== "POST") {
      return new Response("Not found", { status: 404 });
    }
    const { limit } = await request.json<{ limit: number }>();
    return this.state.blockConcurrencyWhile(async () => {
      const today = new Intl.DateTimeFormat("en-CA", { timeZone: "America/Mexico_City", year: "numeric", month: "2-digit", day: "2-digit" }).format(new Date());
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

  async refund(): Promise<void> {
    await this.state.blockConcurrencyWhile(async () => {
      const today = new Date().toISOString().slice(0, 10);
      const record = await this.state.storage.get<{ day: string; count: number }>("usage");
      if (record?.day === today && record.count > 0) {
        await this.state.storage.put("usage", { day: today, count: record.count - 1 });
      }
    });
  }
}

const cors = {
  "Access-Control-Allow-Origin": "*",
  "Access-Control-Allow-Methods": "POST, OPTIONS",
  "Access-Control-Allow-Headers": "Content-Type",
  "Content-Type": "application/json; charset=utf-8",
};

const schema = {
  type: "OBJECT",
  properties: {
    request_id: { type: "STRING" },
    variants: {
      type: "ARRAY",
      minItems: 3,
      maxItems: 3,
      items: {
        type: "OBJECT",
        properties: {
          schema: { type: "STRING", enum: ["gd-gameplay-layout-v1"] },
          variant_id: { type: "STRING" },
          title: { type: "STRING" },
          duration_ms: { type: "INTEGER" },
          difficulty: { type: "STRING", enum: ["Easy", "Normal", "Hard", "Harder", "Insane", "EasyDemon", "MediumDemon", "HardDemon", "InsaneDemon", "ExtremeDemon"] },
          sections: {
            type: "ARRAY",
            items: {
              type: "OBJECT",
              properties: {
                id: { type: "STRING" }, start_ms: { type: "INTEGER" }, end_ms: { type: "INTEGER" },
                mode: { type: "STRING", enum: ["Cube", "Ship", "Wave", "Ball", "UFO", "Robot", "Spider", "Mixed"] },
                intensity: { type: "NUMBER" }
              },
              required: ["id", "start_ms", "end_ms", "mode", "intensity"]
            }
          },
          objects: {
            type: "ARRAY",
            items: {
              type: "OBJECT",
              properties: {
                id: { type: "STRING" },
                kind: { type: "STRING", enum: ["Block", "Platform", "Spike", "Portal", "Orb", "Pad"] },
                editor_object_id: { type: "INTEGER" },
                x: { type: "NUMBER" }, y: { type: "NUMBER" }, time_ms: { type: "INTEGER" },
                section_id: { type: "STRING" }, rotation_degrees: { type: "NUMBER" }, scale: { type: "NUMBER" }
              },
              required: ["id", "kind", "editor_object_id", "x", "y", "time_ms", "section_id", "rotation_degrees", "scale"]
            }
          },
          sync: {
            type: "OBJECT",
            properties: {
              bpm: { type: "NUMBER" }, beat_offset_ms: { type: "INTEGER" },
              beat_markers_ms: { type: "ARRAY", items: { type: "INTEGER" } },
              half_beat_markers_ms: { type: "ARRAY", items: { type: "INTEGER" } },
              drop_markers_ms: { type: "ARRAY", items: { type: "INTEGER" } },
              pause_markers_ms: { type: "ARRAY", items: { type: "INTEGER" } }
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
    if (request.method !== "POST") return json({ ok: false, message: "Método no permitido." }, 405);

    let body: { client_id?: string; prompt?: string; difficulty?: string; mode?: string; duration_seconds?: number; music?: unknown };
    try { body = await request.json(); } catch { return json({ ok: false, message: "Solicitud inválida." }, 400); }

    const clientId = (body.client_id || "").trim();
    const prompt = (body.prompt || "").trim();
    if (!/^[a-zA-Z0-9_-]{16,80}$/.test(clientId) || !prompt || prompt.length > 1200) {
      return json({ ok: false, message: "Falta una descripción válida para generar." }, 400);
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

    const systemPrompt = `Eres un diseñador experto de niveles de Geometry Dash. Devuelve EXACTAMENTE tres layouts completos e independientes, solo gameplay: bloques, plataformas, pinchos, portales, orbes y pads. Nada decorativo. Distribuye objetos de forma jugable, con progresión coherente, cambios de modo y sincronización musical. Usa únicamente IDs de objetos estándar válidos de Geometry Dash, no inventes IDs; si dudas, usa los IDs de gameplay conocidos. Cada sección debe cubrir la duración entera sin huecos ni solapamientos. Cada objeto debe pertenecer a su sección y tener timestamp dentro de ella. Los tres layouts deben ser distintos y completos, no fragmentos. Responde únicamente con el JSON del esquema.`;

    const userPrompt = {
      description: prompt,
      requested_difficulty: body.difficulty || "Insane",
      requested_mode: body.mode || "Mixed",
      duration_seconds: duration,
      music_analysis: body.music || null,
      requirements: "Sincroniza objetos y secciones con beat markers, half beats, drops y pausas cuando haya análisis disponible. No inventes BPM si no se proporcionó audio analizado."
    };

    let upstream: Response;
    try {
      upstream = await fetch("https://generativelanguage.googleapis.com/v1beta/models/gemini-3.8-flash:generateContent", {
        method: "POST",
        headers: { "Content-Type": "application/json", "x-goog-api-key": env.GEMINI_API_KEY },
        body: JSON.stringify({
          systemInstruction: { parts: [{ text: systemPrompt }] },
          contents: [{ role: "user", parts: [{ text: JSON.stringify(userPrompt) }] }],
          generationConfig: {
            temperature: 0.75,
            responseMimeType: "application/json",
            responseJsonSchema: schema,
            maxOutputTokens: 16000
          }
        })
      });
    } catch {
      await stub.fetch("https://quota.local/refund", { method: "POST" });
      return json({ ok: false, code: "AI_UNAVAILABLE", message: "El servicio de IA no está disponible ahora. Inténtalo más tarde." }, 503);
    }

    if (!upstream.ok) {
      await stub.fetch("https://quota.local/refund", { method: "POST" });
      if (upstream.status === 429) {
        return json({ ok: false, code: "AI_BUSY", message: "El servicio de IA está ocupado. Inténtalo más tarde." }, 503);
      }
      return json({ ok: false, code: "AI_ERROR", message: "No se pudo generar el layout. Inténtalo de nuevo más tarde." }, 502);
    }

    try {
      const result: any = await upstream.json();
      const text = result.candidates?.[0]?.content?.parts?.map((part: any) => part.text || "").join("");
      const generated = JSON.parse(text || "{}");
      if (!Array.isArray(generated.variants) || generated.variants.length !== 3) throw new Error("bad response");
      generated.request_id = generated.request_id || crypto.randomUUID();
      for (const layout of generated.variants) {
        if (!Array.isArray(layout.sections) || !layout.sections.length || !Array.isArray(layout.objects) || !layout.objects.length) throw new Error("incomplete layout");
        if (layout.duration_ms !== duration * 1000) throw new Error("wrong duration");
      }
      return json({ ok: true, remaining: Math.max(0, limit - quota.used), data: generated });
    } catch {
      await stub.fetch("https://quota.local/refund", { method: "POST" });
      return json({ ok: false, code: "INVALID_AI_OUTPUT", message: "La IA devolvió un layout incompleto. No se insertó nada; inténtalo otra vez." }, 502);
    }
  }
};
