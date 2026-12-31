# Veyra 0.43.0 · How a private squad connects

Your Mac runs The Pale Shore for you and up to three friends. It owns the simulation, health, damage, upgrades and objectives. It also forwards squad audio. When the host leaves, the session ends.

## Room codes

**Host game** shows six letters and numbers. A slow hash turns them into a room name and a key on the player's own Mac. The host keeps a socket open to the [room service](../rooms/README.md) under that name, with a sealed note: where it can be reached and a single-use pass. A friend's Mac asks once with a sealed note of its own, gets the host's, and both sides then send to every address they know at once. The first way that carries a whole encrypted greeting is kept. Game data and voice never pass through the service.

The older ways to connect below still work, and are no longer in the menu.

## Names and squad stats

Open **Play co-op → Your name** before hosting or joining. Type up to 16 characters and press **Return** to save locally or **Esc** to cancel. The supported characters are English letters, digits, spaces, periods, hyphens, apostrophes and underscores. Leave it blank to use the default slot label. The name is a display label, so verify the Tailscale address separately when approving a join.

Hold **Tab** in the lobby or during play to see the connected players. Release it to dismiss the board. The match continues while the board is open. Each row carries a stable slot number so friends who use the same name remain distinguishable. The same numbers and names appear in **Mute players**.

- **Ping** is the smoothed round trip between each guest and the host, including the game’s packet processing time. The host shows 0 ms. A dash means a recent measurement is unavailable.
- **Kills** go to the player who landed the lethal damage. Shared upgrade progress stays separate.
- **Damage** counts zombie health removed. It includes effects such as burning and poison, retains fractional damage until display and excludes overkill. It excludes crystal damage.
- A new mission clears combat stats and keeps names. Leaving removes the player’s row. A new join starts fresh.

The guest sends its name after joining and periodically repeats it. The host supplies the full roster and match totals four times per second over the existing authenticated channel. The board uses its own packets and never changes the movement or zombie packet layout. Use the same playtest build on all Macs.

## Play across home networks with Tailscale

1. Use the **Veyra Co-op Playtest** build on every Mac. Connect each Mac to Tailscale and allow the guests to reach the host on UDP 47831. The game does not install Tailscale, change its access policy or add devices.
2. On the host, choose **Play co-op → Host via Tailscale → Copy Tailscale code**. Send the `VT8-` code privately. Each friend chooses **Play co-op**, pastes with **⌘V** and selects **Join game**.
3. The host sees the requesting Tailscale IP. Check it with your friend and press **Y** to approve or **N** to decline. You can also click the buttons while the menu is open. Requests expire after 30 seconds. A guest gets no slot or voice traffic before approval.
4. Choose **Start the mission**. Friends can join during play. In **Squad and voice**, choose **Hold V** or **Automatic** for your mic. **Mute players** changes only your own playback. Muting someone on the host keeps their voice available to the rest of the squad.

Veyra binds the game and voice socket to the Mac's Tailscale IPv4 address and interface. This route makes no router mapping request. A shared IPv4 address alone could belong to an ISP. This build requires an active macOS tunnel with both a standard Tailscale IPv4 address and the Tailscale IPv6 prefix. If detection fails, check that Tailscale is connected. IPv6-only and nonstandard address setups are unsupported. If a tunnel changes or disappears for several seconds, reconnect and create a new room.

Tailscale handles connectivity and can [relay traffic](https://tailscale.com/docs/reference/connection-types) when a direct route is unavailable. A relayed path can add latency. The game host remains your Mac. The invitation contains a private room secret, the host's Tailscale address and the game port. It grants no Tailscale access on its own.

## Host through one UDP tunnel

Only the host needs Playit. Use the same Veyra build on every Mac. Click **?** beside **Host via UDP tunnel** or **Paste tunnel address** to read these steps in game. Press **Esc** to go back.

1. **Link the host Mac.** Run [Playit for Mac](https://playit.gg/download/macos), follow its sign-in link and keep it open.
2. **Create a tunnel once.** In [Tunnels](https://playit.gg/account/tunnels), choose **New tunnel** and **Custom UDP**. If asked for software, choose **Other software**, enter Veyra and select **UDP**. Use one port, local IP `127.0.0.1`, local port `47832`. Leave PROXY protocol off.
3. **Paste the public address.** In Playit, click **Copy address**. In Veyra, open **Play co-op → Host via UDP tunnel** and press **⌘V**. Include the assigned public port, as in `game.example:51234`. A leading `udp://` also works.
4. **Invite up to three friends.** Choose **Copy internet code**. Share only this code privately. Each friend opens **Play co-op**, presses **⌘V** and selects **Join game**. Press **Y** for each expected friend, then **Start the mission**.

**After playing**, end the session and stop Playit. Next time, start Playit, reuse the tunnel and share a fresh Veyra code.

**Trouble joining?** Check the agent is online and the tunnel sends UDP to `127.0.0.1:47832`. The public port can differ. Use a public IPv4 address or a hostname that resolves to IPv4. Never paste a web page or sign-in link. Veyra checks the address format, but only a real join confirms connectivity.

**Standalone Mac install.** If you use the [official standalone release](https://github.com/playit-cloud/playit-agent/releases) instead of the Mac app, keep [Start-Playit.command](../tools/Start-Playit.command) next to `playit` and `playitd`. Double-click the launcher and keep its Terminal window open during play. It stores the agent login privately in `~/Library/Application Support/Veyra-Playit`. Never share that folder.

The host runs the simulation. Veyra binds only to IPv4 loopback and accepts the helper's per-guest loopback addresses. No router mapping or STUN lookup occurs in this mode. The helper carries encrypted gameplay and audio and can observe connection metadata. A request alone cannot identify your friend. Approve one person at a time, decline unexpected requests with **N** and check the roster with **Tab**.

## Other connection options

Choose **Host on Wi-Fi** for local play. **Host online** and **Create friend code** use the existing public network flow below. These modes retain their original code-based admission.

```mermaid
sequenceDiagram
    participant H as Host Mac
    participant R as Home router
    participant F as Friend's Mac
    H->>H: Host online opens a UDP socket and creates a random invitation
    opt No public IPv4 on the Mac
        H->>R: Ask for a temporary UDP mapping
        R-->>H: External address and port, or failure
    end
    alt Public IPv4 or global IPv6 available
        H-->>F: Player shares the VS8 code privately
        F->>H: Join with encrypted greeting and guest public key
        H-->>F: Return host public key and a free slot
        F->>H: Confirm the new connection with an encrypted ping
        loop While playing
            F->>H: Movement, actions and optional Opus voice
            H-->>F: Shared game state, infected and other players' voices
        end
        H->>R: Release any automatic mapping when hosting ends
    else Host has no public route
        F->>F: Create friend code on a reachable network
        F-->>H: Share the VG8 code privately
        H->>F: Paste friend code and send an encrypted invitation
        F->>H: Initiate the same encrypted join exchange
    end
```

### Direct online invites

1. Choose **Play co-op → Host online → Copy internet code**. The game asks macOS for a renewable 180-second router mapping. The router can pick a different external port. Veyra uses the assigned port. A compatible public IPv6 address offers another route.
2. Send the code privately. Friends use **Play co-op → Command + V → Join game**. The code carries the host address, UDP port and 16 random invitation bytes. There is no address lookup service.
3. Select **Start the mission**. The host controls the map, enemies, damage, each player’s health, upgrades and objectives. Guests can join during play.

**An available code does not prove internet reachability.** A firewall, nested routers, carrier-grade NAT or incompatible IPv6 connections can prevent joining. A public IPv4 join waits up to 25 seconds. Wi-Fi codes are for the local network. Give the same invitation to all three friends. Only the host needs to be reachable for ordinary joins.

### When automatic mapping fails

1. Check the explanation in the lobby. A local socket can open even when Bonjour is unavailable, the router declines a mapping or an upstream router shares the public address. Veyra leaves the firewall alone.
2. If you want to use a public address check, choose **Check public IPv4**, then **Copy internet code** when the address appears. The game sends a standard [STUN](https://www.rfc-editor.org/rfc/rfc8489.html) binding request from the game socket to [Cloudflare](https://developers.cloudflare.com/realtime/turn/faq/) on UDP 3478. The service sees your public address and port. The request contains no room key, game data or audio. Veyra checks the address again every 20 seconds until you stop the lookup or leave. Copy a fresh code if the address changes.
3. **Unverified** means Veyra learned the address but a friend has yet to establish reachability. Some routers will accept the first gameplay handshake directly. If a guest stalls, they can choose **Get reply code** while joining, then **Copy reply code** and send it privately to the host. This opts that guest into the same address check. The guest should keep that screen open while the host chooses **Paste friend code**. This lets both Macs send from their existing game ports. Reply codes are per guest. A normal direct join needs no reply.
4. The address check can fail if DNS or outbound UDP is unavailable. Restrictive networks may still require a relay. Veyra never automatically sends gameplay through the address service.

### If the host cannot receive connections

A friend can select **Create friend code → Copy friend code** and privately share the resulting VG8 code. The host chooses **Paste friend code** in the online lobby to contact that Mac first. The friend's Mac needs a public route for this to work. The game host stays the same, and the friend joins through the normal authenticated exchange. For each additional friend, repeat the process if the host has no public route.

If both ends reject inbound traffic, direct play can fail. This public connection mode has no relay. Use matching builds.

## During the match

- Guests move, shoot, feel recoil and spend ammunition immediately. The host validates commands and confirms damage and kills. For guest hitscan fire, it samples past zombie poses using measured round-trip delay plus a 60 ms allowance for presentation, capped at 180 ms. It checks current obstructions and spawn identity. The flamethrower keeps its live cone and travel time.
- A 30 Hz worker sends the latest encrypted player or world update. On a slow frame it can retry the same sequence for up to 100 ms. It cannot advance a stalled simulation. The host targets 16 crowd updates per second and retains the existing per-zombie encoding. Voice and effects use separate packets. The receive window remembers 1,024 packet positions per peer. Each listener can hold a one-frame Opus gap for about 20 ms.
- After 350 ms without a valid guest command, that guest gets up to five seconds of protection from targeting and damage. Valid input clears protection. A cooldown prevents repeated gaps from granting permanent immunity. Twelve seconds of total silence closes the connection. Changing addresses or restarting the game requires a fresh join.
- macOS gets an idle-sleep assertion only during hosting. The background timer continues ticking while minimized. Closing the lid, manually sleeping or quitting can still interrupt a game.

## Who can see what

| Question | Answer |
| --- | --- |
| Who gets in? | Tailscale and forwarded joins require network access, the code and host approval. Direct and Wi-Fi modes accept reachable players with the code. The game does not verify a name or account. Do not post the code publicly. End the session and rehost if it leaks. |
| What crosses the internet? | The greeting uses an invitation-derived key. Each host–guest pair then uses libsodium key exchange to derive separate send and receive keys. Authenticated encryption covers game and voice packets. Sequence checks reject duplicates and stale session traffic. |
| Who can hear the radio? | The mic starts off. Hold V or enable automatic voice after granting permission. Transmission pauses in menus and on focus loss. The host receives and forwards compressed voice to other guests, with encryption on each link. The host can hear the squad. Radio static is added on playback. |
| What remains exposed? | Peers see the address they connect to. Encryption does not hide network metadata or guarantee availability. An IP address identifies a connection. Confirm it with your friend. |
| What has been checked? | Two game processes passed direct and reverse joins, combat, voice, upgrades, a five-second interruption, restart and exit. The Tailscale socket test used a loopback stand-in, admitted three guests concurrently and refused a fifth player. A local UDP forwarder test used one shared invite, three approved guests, encrypted input, voice and scene packets, then disconnected the room and rehosted. Router and STUN replies were simulated. External routes, physical microphones and minimized hosting still need live verification. |

## Local verification

From this worktree, build the isolated app and run the tests with the existing RAKT and squad dependencies.

```sh
sh rakt/app.sh build/Veyra-Coop.app -DVEYRA_COOP_PLAYTEST
sh tools/link-test.sh
sh tools/direct-test.sh
sh tools/tailnet-test.sh
sh tools/squad-build.sh
sh tools/squad-play.sh --built
REVERSE_INVITE=1 sh tools/squad-play.sh --built
FORWARDED_INVITE=1 sh tools/squad-play.sh --built
SQUAD_BLIP=1 sh tools/squad-play.sh --built
```

Run the tests in order. The forwarded simulator and the UDP forwarder test both need exclusive access to loopback UDP 47832. Close any tunnel playtest before running them.

To inspect the layout on a Metal-capable Mac without recording the screen, run `SQUAD_BOARD=1 build/squad-check build/board --selftest --size 1600x900`. It renders the actual menu, Playit setup guide and board offscreen with example players and stats.

The playtest build uses a separate app ID and saves in `~/Library/Application Support/Veyra Co-op Playtest`. The simulator uses synthetic voice and no screen capture. For the live check, use two Macs on different networks, confirm the expected IP, decline once, rejoin, approve, then check radio, guest hits and host minimization.

[Network and invitation code](../src/squad/link.h) · [Router mapping](../src/squad/gateway.h) · [Game](../src/squad/game.h) · [Voice](../src/squad/audio.h) · [Mac microphone](../src/squad/mac.h)

Protocol references include [libsodium key exchange](https://doc.libsodium.org/key_exchange), [authenticated encryption](https://doc.libsodium.org/secret-key_cryptography/secretbox), [port mapping](https://www.rfc-editor.org/rfc/rfc6887.html) and [shared address space](https://www.rfc-editor.org/rfc/rfc6598.html).
