# Changelog

All notable project changes are documented here.

## [0.5.0] - 2026-12-24

### Added
- Initial P2P message framing draft with network magic, command, payload length, and CRC32.
- Peer endpoint registry interface.
- Bounded in-memory mempool interface with duplicate transaction-ID rejection.
- CMake build and test scaffolding.
- P2P protocol draft documentation.

### Not implemented yet
- TCP/UDP socket transport and peer discovery.
- Authenticated peer handshake and anti-eclipse protections.
- Persistent mempool and chain database.
- Block relay and chain synchronization.
- Production transaction validation and full consensus integration.
- KAWPOW verifier/miner.

## [0.4.0] - Historical development note
- UTXO and Ed25519 prototype work was described in earlier development notes. Verify source and tests before relying on any previous build claims.
