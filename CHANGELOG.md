# Changelog

All notable project changes are documented here.

## [0.7.0] - 2026-12-24

### Added
- Bounded peer-session registry (maximum 64 sessions).
- Per-peer outstanding PING nonce tracking and matching PONG acknowledgement.
- Deterministic heartbeat timeout queries and sorted timed-out peer lists.
- Unit tests for capacity, endpoint validation, nonce matching, timeout boundaries, and removal.

### Scope
- This is heartbeat state tracking only. It does not perform socket I/O, automatic ping scheduling, or TCP disconnection.
- TCP operations remain blocking and have no I/O deadlines.

## [0.6.0] - 2026-12-24

### Added
- Cross-platform blocking TCP client and listener for IPv4/IPv6.
- Framed message send/receive over TCP with payload-size checks.
- Protocol version, PING, and PONG payload helpers.
- Loopback TCP integration test.
- GitHub Actions build/test matrix for Ubuntu and Windows.

### Limitations
- No encryption, peer authentication, I/O deadlines, peer discovery, or public-network hardening.
- No transaction/block relay, persistent storage, or chain synchronization.

## [0.5.0] - 2026-12-24

### Added
- Initial P2P message framing draft with network magic, command, payload length, and CRC32.
- Peer endpoint registry interface.
- Bounded in-memory mempool interface with duplicate transaction-ID rejection.
- CMake build and test scaffolding.
- P2P protocol draft documentation.

### Not implemented
- TCP/UDP socket transport and peer discovery.
- Authenticated peer handshake and anti-eclipse protections.
- Persistent mempool and chain database.
- Block relay and chain synchronization.
- Production transaction validation and full consensus integration.
- KAWPOW verifier/miner.

## [0.4.0] - Historical development note
- UTXO and Ed25519 prototype work was described in earlier development notes. Verify source and tests before relying on any previous build claims.
