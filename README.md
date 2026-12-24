# ARVION Core

**Status: experimental prototype — not a production blockchain or wallet.**

ARVION is an independent Proof-of-Work blockchain research project written in C++20.

## Initial protocol targets

| Parameter | Target |
|---|---:|
| Native asset | ARV |
| Maximum supply | 21,000,000 ARV |
| Founder allocation | 10% (2,100,000 ARV), not yet implemented |
| Consensus family | Proof of Work |
| Intended GPU PoW | KAWPOW (not yet implemented or validated) |
| Target block interval | 600 seconds |
| Core language | C++20 |

## Current development scope

- P2P message frame with a 1 MiB payload limit and CRC32 corruption check.
- Local peer endpoint registry (not a peer discovery service).
- Bounded in-memory mempool container (does not validate transactions).
- Blocking TCP connect/listen/accept and framed message transport.
- Protocol version, PING, and PONG payload helpers.
- Bounded in-memory peer heartbeat/session tracker: up to 64 endpoint sessions, nonce-matched PONG handling, and timeout detection.
- Automated tests for message framing, loopback TCP, and peer-session state; Ubuntu/Windows CI.

The v0.7 peer-session tracker is a state-management component, not a background network service. It does not open sockets, send heartbeat packets automatically, or disconnect TCP connections.

**Important:** this repository does not yet implement authenticated/encrypted peer connections, socket I/O deadlines, peer discovery, block synchronization, production transaction validation, KAWPOW verification/mining, or a secure wallet. Do not expose this prototype to untrusted networks or use it to store or transfer real funds.

## Build and test

Requirements: CMake 3.20+ and a C++20 compiler.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

On Windows, CMake links Winsock automatically through the project configuration.

## Repository layout

- `include/arvion/` — public interfaces
- `src/` — implementation
- `tests/` — automated tests
- `docs/` — protocol notes and design decisions

See [CHANGELOG.md](CHANGELOG.md) for the development history and [docs/P2P_PROTOCOL.md](docs/P2P_PROTOCOL.md) for the current wire-format draft.
