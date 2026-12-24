# ARVION Tokenomics: Proposed ARV Supply and Block Reward

This document describes the current **proposed** ARVION monetary design. It is a research specification, not an active token contract or deployed blockchain. All values remain subject to implementation, test vectors, review, and possible protocol changes before launch.

## Proposed supply parameters

| Parameter | Proposed value |
|---|---:|
| Currency name | ARVION |
| Ticker | ARV |
| Maximum supply | 21,000,000 ARV |
| Founder allocation | 2,100,000 ARV (10%) |
| Maximum mining allocation | 18,900,000 ARV (90%) |
| Initial block subsidy | 45 ARV |
| Atomic units | 100,000,000 per ARV |
| Target block time | 10 minutes |
| Halving interval | 210,000 blocks |
| Consensus | Proof of Work |
| Intended GPU algorithm | KAWPOW (not implemented) |

## Integer subsidy schedule

The current prototype now includes a deterministic monetary helper in `include/arvion/consensus/monetary.hpp`. Block heights are zero-based. The first 210,000 blocks receive 45 ARV each; the subsidy is halved at heights 210,000, 420,000, and every subsequent 210,000-block boundary.

All amounts are represented as integer atomic units (1 ARV = 100,000,000 units). Each halving rounds down to the nearest atomic unit. This avoids floating-point arithmetic and prevents rounding upward from creating excess supply.

With this exact integer rule, the final nonzero era pays 1 atomic unit per block. The following era pays zero. Summing all eras produces **18,899,999.979 ARV** in scheduled mining issuance, leaving **0.021 ARV** of the 18.9 million ARV mining allocation unissued due to integer round-down. Adding the proposed 2.1 million ARV founder allocation gives a maximum scheduled total of **20,999,999.979 ARV**. The 21 million ARV figure is a hard upper cap, not a promise that every atomic unit will be issued.

The helper functions currently calculate subsidy and cumulative scheduled issuance only. They are not yet wired into block validation, chain state, genesis construction, or transaction accounting. These integration points require consensus tests before the rules can be considered production-ready.

## Founder allocation disclosure

The current proposal reserves 10% of the maximum supply (2.1 million ARV) for the founder allocation. This is an accounting parameter only: no coins have been created, distributed, locked, vested, or placed in a wallet. A final specification should publish the genesis allocation, destination, vesting or lockup policy (if any), and independent verification procedure before launch.

## Mining and rewards

ARVION intends to explore GPU-based Proof-of-Work mining using KAWPOW. KAWPOW has not yet been implemented, integrated, or validated in this repository. There is no live network difficulty, block reward payment, miner, pool, or mining-income data.

Do not buy hardware, pay a third party, or make financial decisions based on the proposed ARVION mining design.

## No price or return promises

ARVION has no verified exchange listing, market price, liquidity, or operating history. The project makes no promises about future value, profit, passive income, or investment returns. A capped supply does not guarantee demand or price appreciation.

## Changes and governance

The monetary policy should be versioned, reviewed publicly, and tested before any public testnet. Any change to supply, subsidy, halving, or founder allocation must be documented with rationale and consensus test vectors.

See [the project README](../README.md), [block header format](BLOCK_FORMAT.md), [development changelog](../CHANGELOG.md), and [public-testnet roadmap](https://github.com/amini89/ARVION-Core/issues/4).
