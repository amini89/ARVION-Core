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

## v0.5 scope

This development stage establishes the first networking foundations:

- A bounded, versioned P2P message frame format.
- Peer endpoint registry (discovery/connection transport is not yet implemented).
- A bounded in-memory mempool with transaction-ID de-duplication.
- Protocol documentation and unit tests.

**Important:** this repository does not yet implement a live P2P node, socket transport, block synchronization, a production transaction validator, KAWPOW verification/mining, or a secure wallet. Do not use it to store or transfer real funds.

## Build

Requirements: CMake 3.20+ and a C++20 compiler.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Repository layout

- `include/arvion/` — public interfaces
- `src/` — implementation
- `tests/` — automated tests
- `docs/` — protocol notes and design decisions

See [CHANGELOG.md](CHANGELOG.md) for the development history and [docs/P2P_PROTOCOL.md](docs/P2P_PROTOCOL.md) for the current wire-format draft.
