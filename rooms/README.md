# Rooms

A small Cloudflare Worker that matches a room code to the Mac that is hosting. Once two players have found each other they talk directly. No game data, voice or name passes through here.

The code itself is never sent. The game derives a room name and a key from it; the Worker sees the name and two sealed notes. It stores nothing: a room is its host's open connection, and ends with it.

- Try it here: `npx wrangler dev`, then `node test.mjs`
- Put it online: `npx wrangler login`, then `npx wrangler deploy`

To use your own instead of the game's: `defaults write local.mountains.veyra.native VeyraRooms https://your-worker.workers.dev`
