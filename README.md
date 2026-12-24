# ARVION Core (ARV) — C++ Proof-of-Work Cryptocurrency Blockchain

ARVION Core is an experimental, open-source cryptocurrency research project exploring an independent **Proof-of-Work (PoW) blockchain** written in **C++20**. Inspired by Bitcoin's fixed-supply model and decentralized digital payments, ARVION plans GPU mining with KAWPOW. This is a pre-launch prototype: the ARV coin, mining rewards, consensus implementation, and exchange listings do not exist yet, and no income or investment return is promised.

[![C++ CI](https://github.com/amini89/ARVION-Core/actions/workflows/ci.yml/badge.svg)](https://github.com/amini89/ARVION-Core/actions/workflows/ci.yml)

> **Pre-launch notice:** ARVION is not Bitcoin, is not a Bitcoin fork, and is not currently a mineable or tradable cryptocurrency. Do not send funds to anyone claiming to sell ARV, offer ARV mining, or guarantee ARV income.

## What is ARVION Core?

ARVION Core aims to become an independent digital currency network for peer-to-peer payments. Its design research explores familiar cryptocurrency concepts—Proof of Work, a capped coin supply, block rewards, halving, GPU mining, and a peer-to-peer node network—while developing a separate codebase.

The project is open source so developers and cryptocurrency researchers can inspect the code, review protocol decisions, report bugs, and contribute to the roadmap.

## Planned cryptocurrency parameters

| Parameter | Current design target |
|---|---:|
| Project | ARVION |
| Ticker symbol | ARV |
| Network type | Independent blockchain |
| Consensus | Proof of Work (PoW) |
| Intended mining algorithm | KAWPOW (planned; not implemented) |
| Intended mining hardware | GPU (planned) |
| Maximum supply | 21,000,000 ARV |
| Initial block reward | 45 ARV (proposed) |
| Target block interval | 600 seconds |
| Halving interval | 210,000 blocks |
| Founder allocation | 10% / 2,100,000 ARV (proposed; not issued) |
| Implementation language | C++20 |

These are design targets, not a deployed monetary system. The consensus rules, emission arithmetic, genesis allocation, and mining implementation must be completed and independently tested before a public testnet or launch.

Read the [ARVION tokenomics and supply design](docs/TOKENOMICS.md).

## ARVION and Bitcoin: what is the relationship?

Bitcoin is the established cryptocurrency that popularized a decentralized Proof-of-Work network and a limited supply. ARVION takes inspiration from those broad design ideas, including a proposed 21-million-unit cap, but it is intended to be a separate blockchain with its own implementation and protocol.

ARVION does not currently offer Bitcoin's network security, liquidity, adoption, infrastructure, or operating history. It should be treated as an early-stage software experiment—not as a Bitcoin replacement or an investment alternative.

See [ARVION vs. Bitcoin](docs/ARVION_VS_BITCOIN.md) for a factual design comparison.

## Development status

The default `main` branch contains early C++20 P2P framing, peer registry, mempool scaffolding, cross-platform TCP transport, and caller-driven peer heartbeat coordination. The v0.10 networking work has been merged in [pull request #6](https://github.com/amini89/ARVION-Core/pull/6). The v0.11 monetary schedule has been merged in [pull request #9](https://github.com/amini89/ARVION-Core/pull/9). The v0.12 block-header format has been merged. The v0.13 transaction serialization and transaction-ID implementation has been merged. The v0.14 Merkle-tree module has been merged. The v0.15 in-memory UTXO accounting module has been merged. The v0.16 transaction-authorization verifier and pinned libsecp256k1 integration have been merged. The v0.17 signature-validated UTXO entry point has been merged. The v0.18 undo-hardening and active-chain transaction-identity work has been merged in [pull request #21](https://github.com/amini89/ARVION-Core/pull/21). The v0.19 canonical block-body format, header-based block ID, and Merkle commitment checks have been merged in [pull request #23](https://github.com/amini89/ARVION-Core/pull/23). The v0.20 coinbase format and reward-cap checks have been merged in [pull request #24](https://github.com/amini89/ARVION-Core/pull/24). The v0.21 atomic block-connection and block-level undo implementation has been merged in [pull request #25](https://github.com/amini89/ARVION-Core/pull/25). The v0.22 founder-allocation genesis template and revised mining schedule have been merged in [pull request #26](https://github.com/amini89/ARVION-Core/pull/26). The v0.23 128-byte KAWPOW-aware header and separate seal-hash preimage are under review; proof verification and difficulty rules remain future work.

- [Project roadmap and public-testnet prerequisites](https://github.com/amini89/ARVION-Core/issues/4).
- [Protocol draft](docs/P2P_PROTOCOL.md).
- [Tokenomics and integer issuance rules](docs/TOKENOMICS.md).
- [Block header and body format draft](docs/BLOCK_FORMAT.md).
- [Merkle tree format draft](docs/MERKLE_TREE.md).
- [UTXO accounting, transaction validation, and undo model](docs/UTXO_ACCOUNTING.md).
- [Transaction authorization proposal](docs/TRANSACTION_AUTHORIZATION.md).
- [Transaction format draft](docs/TRANSACTION_FORMAT.md).
- [Changelog](CHANGELOG.md).

### Implemented in the current codebase

- C++20 and CMake project structure.
- P2P message framing with network magic, command, payload length, and CRC32 corruption detection.
- Initial peer endpoint registry and bounded in-memory mempool container.
- Cross-platform blocking TCP transport and basic protocol message helpers.
- Peer session tracking and caller-driven PING/PONG heartbeat coordination with timeout removal.
- Fixed-point ARV subsidy and cumulative issuance helpers; not yet integrated into block validation.
- Canonical 96-byte block-header serialization and structural checks; not yet connected to block hashing or proof-of-work.
- Canonical transaction serialization and SHA256d transaction IDs; not yet integrated with UTXO validation or block bodies.
- Deterministic SHA256d Merkle-root construction with mutation detection; not yet integrated with block validation.
- Experimental in-memory UTXO accounting with undo records; a new v0.17 API verifies all v1 input signatures and output templates before accounting, but is not yet connected to mempool/block admission.
- Per-input v1 secp256k1 ECDSA authorization verification using SHA256d, compressed public keys, and compact low-S signatures.
- Ubuntu and Windows GitHub Actions build/test workflow.

### Not implemented yet

- Production Proof-of-Work consensus or KAWPOW verification/mining.
- Block identifier hashing, target validation, or difficulty adjustment.
- Per-input v1 secp256k1 ECDSA authorization verification is implemented. A v0.17 UTXO entry point composes input authorization with accounting and validates output templates; block/mempool admission, coinbase creation/reward validation, and full block consensus remain unimplemented.
- Genesis block, full block validation, chain selection, or reorganization handling.
- Persistent blockchain storage and network synchronization.
- Production transaction validation, wallet, or private-key management.
- Authenticated/encrypted peer networking and public peer discovery.
- Public testnet, mainnet, exchange listing, or live ARV balances.

## Cryptocurrency mining and income: important facts

People often search for crypto mining, GPU mining, Bitcoin mining profitability, and ways to earn cryptocurrency. ARVION is not currently mineable. KAWPOW is only the intended algorithm; no validated ARVION miner, network difficulty, live block reward, or mining pool exists.

There is therefore no legitimate ARVION mining income or profitability calculation today. GPU ownership does not create ARV rewards, and no one should promise guaranteed returns, presale profits, or a future ARV price.

Read the [mining and earnings FAQ](docs/FAQ.md) before relying on claims about ARVION.

## Build the current prototype

Requirements: CMake 3.22+, C and C++20 compilers, and OpenSSL development libraries on non-Windows platforms. The build downloads a SHA256-pinned libsecp256k1 v0.8.0 release archive through CMake FetchContent on first configure. Windows uses the system BCrypt provider for SHA-256.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

On Windows, CMake links Winsock through the project configuration.

## Get involved

- **Developers:** read [CONTRIBUTING.md](CONTRIBUTING.md) and open a focused issue or pull request.
- **Protocol reviewers:** review [P2P_PROTOCOL.md](P2P_PROTOCOL.md) and propose changes with rationale and test cases.
- **New visitors:** start with [What is ARVION?](docs/OVERVIEW.md), [tokenomics](docs/TOKENOMICS.md), and the [FAQ](docs/FAQ.md).
- **Follow development:** watch the repository and review the public roadmap.

## Security and risk notice

This repository is experimental software. It has not received a full independent security audit and must not be exposed to untrusted networks or used to store, send, or receive real funds. Cryptocurrency mining can consume electricity and damage hardware; no mining return is guaranteed. Never share seed phrases or private keys with anyone claiming to represent ARVION.

## License

A repository license must be confirmed and added before downstream users can safely assume reuse permissions.
