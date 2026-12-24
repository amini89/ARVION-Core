# What Is ARVION Core? An Open-Source Cryptocurrency Research Project

ARVION Core is an early-stage project to research and build an independent **Proof-of-Work cryptocurrency blockchain** in C++20. Its proposed native currency is ARV, with a design target of 21 million units and a ten-minute block interval. The project is inspired by Bitcoin's decentralized payment model, but ARVION is a separate codebase and does not currently operate a live blockchain.

## Why build another cryptocurrency?

The goal is to learn, document, and progressively implement the components required by an independent digital-currency network:

- A verifiable Proof-of-Work consensus protocol.
- A peer-to-peer network for independent nodes.
- Transaction and block validation.
- A transparent issuance schedule and fixed maximum supply.
- GPU mining, if the planned KAWPOW algorithm is implemented and validated.
- Wallet and payment infrastructure after security review.

These are engineering goals, not claims that the features are already available.

## How ARVION Core relates to Bitcoin

Bitcoin is the best-known example of a decentralized Proof-of-Work cryptocurrency. ARVION borrows high-level design concepts such as a capped supply and permissionless peer-to-peer payments. It is not Bitcoin, is not a Bitcoin fork, and does not inherit Bitcoin's security, liquidity, hash rate, user base, or market value.

The proposed ARVION supply cap is 21 million ARV. Similarity in the supply target does not make the projects equivalent.

Read [ARVION vs. Bitcoin](ARVION_VS_BITCOIN.md) for the differences and [tokenomics](TOKENOMICS.md) for the proposed issuance model.

## Project identity\n\nThis repository is the canonical source for ARVION Core, an independent C++20 Proof-of-Work blockchain research project. It is not affiliated with other apps, wallets, or digital-currency projects that use similar Arvion names.\n\n## Current development stage

ARVION is a pre-launch software prototype. The current default branch contains early message framing, TCP networking scaffolding, peer registry, and mempool container code. The latest peer-network heartbeat work is available for review in [pull request #6](https://github.com/amini89/ARVION-Core/pull/6) and is not yet merged into `main`.

The following are not available:

- Live ARV coins or balances.
- A public testnet or mainnet.
- A working KAWPOW miner or mining pool.
- Exchange trading or a verified market price.
- A production wallet or audited consensus implementation.

## Who should follow the project?

ARVION may be relevant to C++ developers, blockchain protocol researchers, cryptocurrency learners, and people interested in Proof-of-Work, peer-to-peer networking, GPU mining design, and transparent coin issuance.

## How to participate

1. Read the [README](../README.md) and [P2P protocol draft](P2P_PROTOCOL.md).
2. Review open issues and the [public-testnet roadmap](https://github.com/amini89/ARVION-Core/issues/4).
3. Reproduce the current build and tests.
4. Report bugs or propose specific improvements through GitHub Issues.

## Important notice

ARVION is experimental and unaudited. It is not an investment product, does not offer guaranteed income, and should not be used for real payments or funds.
