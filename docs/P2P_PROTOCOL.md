# ARVION P2P protocol — draft v0.9

Provisional message envelope, blocking TCP transport, peer heartbeat state, bounded per-socket I/O timeouts, and a synchronous multi-peer connection owner. Not production-ready.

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

## v0.6 messages

- `version`: one unsigned 32-bit protocol version; current value is 1.
- `ping`: one unsigned 64-bit nonce.
- `pong`: echoes the unsigned 64-bit nonce.

## v0.7 peer heartbeat state

The `PeerSessions` component maintains at most 64 endpoint sessions in memory. A caller registers an endpoint, records an outstanding ping nonce and send time, and reports a pong. A pong is accepted only when its nonce matches the outstanding ping. Timeout queries use a configurable positive duration (30 seconds by default) and a monotonic clock.

## v0.8 socket deadlines

`TcpSocket::set_io_timeout(milliseconds)` configures both `SO_RCVTIMEO` and `SO_SNDTIMEO` on an established socket. Accepted values are 1 ms through 24 hours. A timeout causes the corresponding blocking socket operation to fail and the existing send/receive API reports failure (or an empty optional for receive).

These deadlines do not cover DNS lookup, TCP connection establishment, or listener accept. Callers must treat timeout as a transport failure and close/retry the socket according to their policy.

## v0.9 multi-peer manager

`PeerNetwork` owns up to 64 established `TcpSocket` objects, indexed by a caller-provided endpoint label. Adding a peer requires an open socket and successfully applies the manager's configured send/receive timeout. The manager supports:

- `add_peer(endpoint, socket)` with duplicate and capacity checks.
- `send_to(endpoint, message)` and `receive_from(endpoint)`.
- `broadcast(message)` to all currently registered peers.
- `remove_peer(endpoint)` and a sorted endpoint snapshot.

The manager is deliberately synchronous and does not create threads. Callers control when to poll peers and must avoid concurrent access to the same manager/socket. A failed send is reported but does not silently remove the peer. Receive returns an empty optional on timeout or transport failure; the caller should then decide whether to remove the connection. The endpoint label is not an authenticated network identity.

## Security limitations

- No encryption, peer authentication, identity keys, or authenticated handshake.
- No peer discovery, address gossip, rate limiting, peer scoring, or eclipse/Sybil defenses.
- No block relay, transaction relay, persistent storage, or chain synchronization.
- DNS, TCP connect, and listener accept still have no operation deadlines.
- Do not expose this prototype to the public internet or use it for real funds.
- Before public testnet, add authenticated peer identity, network/chain identifiers, connection limits, bounded connect/accept operations, fuzzing, and adversarial tests.
