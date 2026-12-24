# ARVION P2P protocol — draft v0.7

Provisional message envelope and blocking TCP transport with a configurable receive deadline. Not production-ready.

## Frame layout
All integer fields are little-endian.

| Offset | Length | Field |
|---:|---:|---|
| 0 | 4 | Network magic: `41 52 56 31` (ASCII `ARV1`, provisional) |
| 4 | 12 | ASCII command, NUL-padded |
| 16 | 4 | Payload length |
| 20 | 4 | CRC32 of payload |
| 24 | variable | Payload |

Maximum payload: 1 MiB. CRC32 detects accidental corruption only; it is not authentication or encryption.

## v0.6 commands
- `version`: one unsigned 32-bit protocol version; current value is 1.
- `ping`: one unsigned 64-bit nonce.
- `pong`: echoes the unsigned 64-bit nonce.

## v0.7 TCP receive deadline
Applications may call `TcpSocket::set_receive_timeout(std::chrono::milliseconds)` with a positive duration. The setting is applied at the OS socket layer and affects subsequent receive calls. A timeout, EOF, malformed frame, or incomplete frame causes `receive()` to close the socket and return no message. Closing is intentional: after a partial frame has been consumed, continuing to parse the same byte stream would be unsafe.

The timeout is a receive-side deadline only. DNS resolution, TCP connect, accept, and send remain blocking in this release.

## Limitations and security
- No encryption, peer authentication, identity keys, or authenticated handshake.
- No connect/send/accept deadlines or non-blocking event loop.
- No peer discovery, address gossip, rate limiting, peer scoring, or eclipse/Sybil defenses.
- No block relay, transaction relay, persistent storage, or chain synchronization.
- Do not expose this prototype to the public internet or use it for real funds.
- Before public testnet, add bounded I/O deadlines, authenticated peer identity, network/chain identifiers, connection limits, fuzzing, and adversarial tests.
