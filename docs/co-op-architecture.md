# Veyra 0.40.0 · How a private squad connects

Your Mac runs The Pale Shore for you and up to three friends. It owns the simulation, health, damage, upgrades and objectives. It also forwards squad audio. When the host leaves, the session ends.

## Play across home networks with Tailscale

1. Use the **Veyra Co-op Playtest** build on every Mac. Connect each Mac to Tailscale and allow the guests to reach the host on UDP 47831. The game does not install Tailscale, change its access policy or add devices.
2. On the host, choose **Play co-op → Host via Tailscale → Copy Tailscale code**. Send the `VT5-` code privately. Each friend chooses **Play co-op**, pastes with **⌘V** and selects **Join game**.
3. The host sees the requesting Tailscale IP. Check it with your friend and press **Y** to approve or **N** to decline. You can also click the buttons while the menu is open. Requests expire after 30 seconds. A guest gets no slot or voice traffic before approval.
4. Choose **Start the mission**. Friends can join during play. In **Squad and voice**, choose **Hold V** or **Automatic** for your mic. **Mute players** changes only your own playback. Muting someone on the host keeps their voice available to the rest of the squad.

Veyra binds the game and voice socket to the Mac's Tailscale IPv4 address and interface. This route makes no router mapping request. A shared IPv4 address alone could belong to an ISP. This build requires an active macOS tunnel with both a standard Tailscale IPv4 address and the Tailscale IPv6 prefix. If detection fails, check that Tailscale is connected. IPv6-only and nonstandard address setups are unsupported. If a tunnel changes or disappears for several seconds, reconnect and create a new room.

Tailscale handles connectivity and can [relay traffic](https://tailscale.com/docs/reference/connection-types) when a direct route is unavailable. A relayed path can add latency. The game host remains your Mac. The invitation contains a private room secret, the host's Tailscale address and the game port. It grants no Tailscale access on its own.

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
        H-->>F: Player shares the VS5 code privately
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
        F-->>H: Share the VG5 code privately
        H->>F: Paste friend code and send an encrypted invitation
        F->>H: Initiate the same encrypted join exchange
    end
```

### Direct online invites

1. Choose **Play co-op → Host online → Copy internet code**. The game asks macOS for a renewable 180-second router mapping when needed. A compatible public IPv6 address offers another route.
2. Send the code privately. Friends use **Play co-op → Command + V → Join game**. The code carries the host address, UDP port and 16 random invitation bytes. There is no address lookup service.
3. Select **Start the mission**. The host controls the map, enemies, damage, each player’s health, upgrades and objectives. Guests can join during play.

**An available code does not prove internet reachability.** A firewall, nested routers, carrier-grade NAT or incompatible IPv6 connections can prevent joining. After 12 seconds without a connection, the guest sees an error. Wi-Fi codes are for the local network.

### If the host cannot receive connections

A friend can select **Create friend code → Copy friend code** and privately share the resulting VG5 code. The host chooses **Paste friend code** in the online lobby to contact that Mac first. The friend's Mac needs a public route for this to work. The game host stays the same, and the friend joins through the normal authenticated exchange. For each additional friend, repeat the process if the host has no public route.

If both ends reject inbound traffic, direct play can fail. This public connection mode has no relay. Use matching builds.

## During the match

- Guests move, shoot, feel recoil and spend ammunition immediately. The host validates commands and confirms damage and kills. For guest hitscan fire, it samples past zombie poses using measured round-trip delay plus a 60 ms allowance for presentation, capped at 180 ms. It checks current obstructions and spawn identity. The flamethrower keeps its live cone and travel time.
- A 30 Hz worker sends the latest encrypted player or world update. On a slow frame it can retry the same sequence for up to 100 ms. It cannot advance a stalled simulation. The host targets 16 crowd updates per second and retains the existing per-zombie encoding. Voice and effects use separate packets. The receive window remembers 1,024 packet positions per peer. Each listener can hold a one-frame Opus gap for about 20 ms.
- After 350 ms without a valid guest command, that guest gets up to five seconds of protection from targeting and damage. Valid input clears protection. A cooldown prevents repeated gaps from granting permanent immunity. Twelve seconds of total silence closes the connection. Changing addresses or restarting the game requires a fresh join.
- macOS gets an idle-sleep assertion only during hosting. The background timer continues ticking while minimized. Closing the lid, manually sleeping or quitting can still interrupt a game.

## Who can see what

| Question | Answer |
| --- | --- |
| Who gets in? | Tailscale joins require network access, the code and host approval. Other modes accept anyone reachable with the code. The game does not verify a name or account. Do not post the code publicly. End the session and rehost if it leaks. |
| What crosses the internet? | The greeting uses an invitation-derived key. Each host–guest pair then uses libsodium key exchange to derive separate send and receive keys. Authenticated encryption covers game and voice packets. Sequence checks reject duplicates and stale session traffic. |
| Who can hear the radio? | The mic starts off. Hold V or enable automatic voice after granting permission. Transmission pauses in menus and on focus loss. The host receives and forwards compressed voice to other guests, with encryption on each link. The host can hear the squad. Radio static is added on playback. |
| What remains exposed? | Peers see the address they connect to. Encryption does not hide network metadata or guarantee availability. An IP address identifies a connection. Confirm it with your friend. |
| What has been checked? | Two game processes passed direct and reverse joins, combat, voice, upgrades, a five-second interruption, restart and exit. The Tailscale socket test used a loopback stand-in, admitted three guests concurrently and refused a fifth player. The router test used simulated responses. A real Tailscale route, physical microphones and minimized hosting still need live verification. |

## Local verification

From this worktree, build the isolated app and run the tests with the existing RAKT and squad dependencies.

```sh
sh rakt/app.sh build/Veyra-Coop.app -DVEYRA_COOP_PLAYTEST
sh tools/link-test.sh
sh tools/tailnet-test.sh
sh tools/squad-build.sh
sh tools/squad-play.sh --built
REVERSE_INVITE=1 sh tools/squad-play.sh --built
SQUAD_BLIP=1 sh tools/squad-play.sh --built
```

The playtest build uses a separate app ID and saves in `~/Library/Application Support/Veyra Co-op Playtest`. The simulator uses synthetic voice and no screen capture. For the live check, use two Macs on different networks, confirm the expected IP, decline once, rejoin, approve, then check radio, guest hits and host minimization.

[Network and invitation code](../src/squad/link.h) · [Router mapping](../src/squad/gateway.h) · [Game](../src/squad/game.h) · [Voice](../src/squad/audio.h) · [Mac microphone](../src/squad/mac.h)

Protocol references include [libsodium key exchange](https://doc.libsodium.org/key_exchange), [authenticated encryption](https://doc.libsodium.org/secret-key_cryptography/secretbox), [port mapping](https://www.rfc-editor.org/rfc/rfc6887.html) and [shared address space](https://www.rfc-editor.org/rfc/rfc6598.html).
