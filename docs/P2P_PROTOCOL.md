# ARVION P2P protocol — draft v0.5

This document describes a provisional message envelope. It is not yet a complete peer-to-peer protocol.

## Frame layout

All integer fields are little-endian.

| Offset | Length | Field |
|---:|---:|---|
| 0 | 4 bytes | Network magic: `41 52 56 31` (ASCII `ARV1`, provisional) |
| 4 | 12 bytes | ASCII command, NUL-padded |
| 16 | 4 bytes | Payload length |
| 20 | 4 bytes | CRC32 of payload |
| 24 | variable | Payload |

Maximum payload: 1 MiB. Receivers must reject unknown network magic, malformed commands, oversized payloads, truncated frames, trailing bytes, and checksum mismatches.

CRC32 is only an accidental-corruption check. It provides no authenticity, confidentiality, or protection against a malicious peer.

## Initial command vocabulary (reserved)

- `version` — protocol version and node capabilities (not implemented)
- `verack` — handshake acknowledgement (not implemented)
- `ping` / `pong` — liveness check (not implemented)
- `addr` — peer endpoint announcements (not implemented)
- `inv` — inventory announcements (not implemented)
- `getdata` — request block/transaction data (not implemented)
- `tx` — transaction relay (not implemented)
- `block` — block relay (not implemented)
- `getheaders` / `headers` — chain synchronization (not implemented)

## Security requirements before public testnet

1. Add a versioned handshake with chain/network identifiers.
2. Enforce per-peer message and bandwidth limits.
3. Add connection timeouts, duplicate-connection handling, and peer scoring.
4. Authenticate no peer solely by its advertised address.
5. Protect against eclipse/Sybil attacks through diverse peer selection and outbound connection limits.
6. Validate all transaction and block payloads before relay or storage.
7. Replace or supplement CRC32 with a cryptographic message checksum if the final protocol requires it.
8. Fuzz the parser and run sanitizers before exposing nodes to untrusted peers.

## Current implementation boundary

v0.5 implements only message encoding/decoding, a local peer endpoint registry, and a bounded in-memory transaction container. There is no socket transport, peer discovery, handshake, message relay, disk persistence, or chain synchronization yet.
