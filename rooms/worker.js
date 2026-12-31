// Veyra rooms. A host keeps one socket open; a friend with the same code asks
// once. Each is handed the other's sealed note, and they then talk directly.
//
// The room's name is derived from the code on the players' Macs, and the notes
// are sealed with a key from the same code, so neither is readable here.
// Nothing is stored: a room is its host's open socket and ends with it.
import { DurableObject } from "cloudflare:workers";

const most = 512; // bytes in a note
const say = (status, text) => new Response(text, { status, headers: { "cache-control": "no-store" } });

export default {
  async fetch(request, env) {
    const url = new URL(request.url);
    const at = /^\/v1\/(host|join)\/([0-9a-f]{32})$/.exec(url.pathname);
    if (!at) return say(404, "Veyra rooms");
    const [, what, id] = at;
    if (!/^[0-9A-Za-z]{1,4}$/.test(url.searchParams.get("age") ?? "")) return say(400, "age");
    const from = request.headers.get("cf-connecting-ip") ?? "local";
    if (what === "host") {
      if (request.headers.get("upgrade")?.toLowerCase() !== "websocket") return say(426, "socket");
      if (!/^[0-9a-f]{32}$/.test(request.headers.get("x-owner") ?? "")) return say(400, "owner");
    } else {
      if (request.method !== "POST") return say(405, "post");
      const size = Number(request.headers.get("content-length") ?? NaN);
      if (!(size > 0 && size <= most)) return say(413, "size");
    }
    const { success } = await (what === "host" ? env.HOSTS : env.JOINS).limit({ key: from });
    if (!success) return say(429, "slow down");
    return env.ROOMS.get(env.ROOMS.idFromName(id)).fetch(request);
  },
};

export class Room extends DurableObject {
  constructor(ctx, env) {
    super(ctx, env);
    // Answered without waking the room, so an idle lobby costs nothing.
    ctx.setWebSocketAutoResponse(new WebSocketRequestResponsePair("ping", "pong"));
  }
  host() {
    return this.ctx.getWebSockets().find((s) => s.readyState === WebSocket.OPEN);
  }
  async fetch(request) {
    const url = new URL(request.url), age = url.searchParams.get("age");
    if (url.pathname.startsWith("/v1/host/")) {
      const owner = request.headers.get("x-owner");
      for (const old of this.ctx.getWebSockets()) {
        if (old.readyState !== WebSocket.OPEN) continue;
        if (old.deserializeAttachment()?.owner !== owner) return say(409, "taken");
        old.close(4000, "replaced"); // the same Mac, back after a dropped connection
      }
      const [client, server] = Object.values(new WebSocketPair());
      this.ctx.acceptWebSocket(server);
      server.serializeAttachment({ owner, age, note: null, asked: 0, since: 0 });
      return new Response(null, { status: 101, webSocket: client });
    }
    const host = this.host(), room = host?.deserializeAttachment();
    if (!room?.note) return say(404, "no room");
    if (room.age !== age) return say(409, "version");
    const now = Date.now();
    if (now - room.since > 60000) { room.since = now; room.asked = 0; }
    if (++room.asked > 24) return say(429, "busy");
    host.serializeAttachment(room);
    const note = await request.arrayBuffer();
    if (!note.byteLength || note.byteLength > most) return say(413, "size");
    try { host.send(note); } catch { return say(404, "no room"); }
    return new Response(room.note, { headers: { "content-type": "application/octet-stream", "cache-control": "no-store" } });
  }
  webSocketMessage(socket, note) {
    if (typeof note === "string" || !note.byteLength || note.byteLength > most) return socket.close(1008, "note");
    const room = socket.deserializeAttachment();
    room.note = note;
    socket.serializeAttachment(room);
  }
  webSocketClose(socket, code) { try { socket.close(code === 1005 || code === 1006 ? 1000 : code); } catch {} }
  webSocketError() {}
}
