# Veyra 0.40.0 · How a private squad connects

Your Mac runs the island for up to three friends. The game has no hosted lobby, cloud server or external voice service. Every guest connects directly to the host. When the host ends the session, everyone disconnects.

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
        H-->>F: Player shares the VS2 code privately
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
        F-->>H: Share the VG2 code privately
        H->>F: Paste friend code and send an encrypted invitation
        F->>H: Initiate the same encrypted join exchange
    end
```

## Getting in

1. Choose **Play co-op → Host online → Copy internet code**. The game asks macOS for a renewable 180-second router mapping when needed. A compatible public IPv6 address offers another route.
2. Send the code privately. Friends use **Play co-op → Command + V → Join game**. The code carries the host address, UDP port and 16 random invitation bytes. There is no address lookup service.
3. Select **Start the mission**. The host controls the map, enemies, damage, team health, upgrades and objectives. Guests animate their own movement and send commands. The host targets roughly 30 state updates and 15 crowd updates per second. Guests can join during play.

**An available code does not prove internet reachability.** A firewall, nested routers, carrier-grade NAT or incompatible IPv6 connections can prevent joining. After 12 seconds without a connection, the guest sees an error. Wi-Fi codes are for the local network.

## If the host cannot receive connections

A friend can select **Create friend code → Copy friend code** and privately share the resulting VG2 code. The host chooses **Paste friend code** in the online lobby to contact that Mac first. The friend's Mac needs a public route for this to work. The game host stays the same, and the friend joins through the normal authenticated exchange. For each additional friend, repeat the process if the host has no public route.

If both ends reject inbound traffic, direct play can fail. There is no relay. Everyone needs 0.40.0 because earlier versions use a different invitation format.

## Who can see what

| Question | Answer |
| --- | --- |
| Who gets in? | Anyone holding the code can claim an open slot. The game does not verify a name or account. Do not post the code publicly. End the session and rehost if it leaks. |
| What crosses the internet? | The greeting uses an invitation-derived key. Each host–guest pair then uses libsodium key exchange to derive separate send and receive keys. Authenticated encryption covers game and voice packets. Sequence checks reject duplicates and stale session traffic. |
| Who can hear the radio? | The mic starts off. Hold V or enable automatic voice after granting permission. Transmission pauses in menus and on focus loss. The host receives and forwards compressed voice to other guests, with encryption on each link. The host can hear the squad. Radio static is added on playback. |
| What remains exposed? | Peers see the address they connect to. Encryption does not hide network metadata or guarantee availability. There are no individual admission approvals, kicks or network-level denial-of-service guarantees. |
| What has been checked? | Two local game processes connected with a friend code and exchanged movement, a confirmed kill, health, synthetic voice, restart and exit. Four sockets tested capacity and a fifth player was refused. The router test used simulated responses. Two internet connections and physical microphones still need a live test. |

[Network and invitation code](../src/squad/link.h) · [Router mapping](../src/squad/gateway.h) · [Game](../src/squad/game.h) · [Voice](../src/squad/audio.h) · [Mac microphone](../src/squad/mac.h)

Protocol references include [libsodium key exchange](https://doc.libsodium.org/key_exchange), [authenticated encryption](https://doc.libsodium.org/secret-key_cryptography/secretbox), [port mapping](https://www.rfc-editor.org/rfc/rfc6887.html) and [shared address space](https://www.rfc-editor.org/rfc/rfc6598.html).
