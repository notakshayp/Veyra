// node rooms/test.mjs http://127.0.0.1:8787   (against `npx wrangler dev`)
import assert from "node:assert";
const at = process.argv[2] ?? "http://127.0.0.1:8787", hex = () => [...crypto.getRandomValues(new Uint8Array(16))].map((b) => b.toString(16).padStart(2, "0")).join("");
// Online, Cloudflare refuses a made-up address, and answers take longer.
const local = at.startsWith("http://127.0.0.1");
const ip = () => !local ? {} : ({ "cf-connecting-ip": `10.${[0, 0, 0].map(() => (Math.random() * 250) | 0).join(".")}` });
const host = (id, owner, age = "7") => new Promise((ok, no) => {
  const s = new WebSocket(`${at.replace("http", "ws")}/v1/host/${id}?age=${age}`, { headers: { "x-owner": owner, ...ip() } });
  s.binaryType = "arraybuffer"; s.got = []; s.onmessage = (m) => s.got.push(m.data); s.onopen = () => ok(s); s.onerror = () => no(new Error("refused"));
});
const join = (id, body, age = "7", from = ip()) => fetch(`${at}/v1/join/${id}?age=${age}`, { method: "POST", body, headers: from });
const rest = (ms) => new Promise((r) => setTimeout(r, local ? ms : ms * 6)), bytes = (...b) => new Uint8Array(b);
const id = hex(), owner = hex();
assert.equal((await join(id, bytes(1))).status, 404); console.log("PASS no room under an unused code");
const a = await host(id, owner);
assert.equal((await join(id, bytes(1))).status, 404); a.send(bytes(9, 8, 7)); await rest(150);
const r = await join(id, bytes(1, 2, 3)); assert.equal(r.status, 200); assert.deepEqual([...new Uint8Array(await r.arrayBuffer())], [9, 8, 7]);
await rest(150); assert.deepEqual([...new Uint8Array(a.got[0])], [1, 2, 3]); console.log("PASS notes change hands");
a.send(bytes(5)); await rest(150); assert.deepEqual([...new Uint8Array(await (await join(id, bytes(4))).arrayBuffer())], [5]); console.log("PASS a newer note replaces the old");
assert.equal((await join(id, bytes(1), "6")).status, 409); console.log("PASS another version is told so");
await assert.rejects(host(id, hex())); assert.equal(a.readyState, 1); console.log("PASS a stranger cannot take the room");
a.send("ping"); await rest(100); assert.ok(a.got.includes("pong")); console.log("PASS idle rooms are kept alive");
const b = await host(id, owner); b.send(bytes(6)); await rest(200); assert.deepEqual([...new Uint8Array(await (await join(id, bytes(4))).arrayBuffer())], [6]); console.log("PASS the same host comes back");
assert.equal((await join(id, new Uint8Array(513))).status, 413); assert.equal((await fetch(at + "/v1/join/nonsense")).status, 404); console.log("PASS malformed requests refused");
b.close(); await rest(300); assert.equal((await join(id, bytes(1))).status, 404); console.log("PASS the room ends with its host");
const one = ip(); let limited = 0; for (let i = 0; i < 30; i++) if ((await join(hex(), bytes(1), "7", one)).status === 429) limited++;
console.log(limited ? `PASS guessing is slowed (${limited} of 30 refused)` : "NOTE guessing not slowed here"); process.exit(limited ? 0 : 3);
