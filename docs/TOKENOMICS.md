# ARVION Tokenomics: Proposed ARV Supply and Block Reward

This document describes the current **proposed** ARVION monetary design. It is a research specification, not an active token contract or deployed blockchain. All values remain subject to implementation, test vectors, review, and possible protocol changes before launch.

## Proposed supply parameters

| Parameter | Proposed value |
|---|---:|
| Currency name | ARVION |
| Ticker | ARV |
| Maximum supply | 21,000,000 ARV |
| Founder allocation | 2,100,000 ARV (10%) |
| Mining allocation | 18,900,000 ARV (90%) |
| Initial block subsidy | 45 ARV |
| Target block time | 10 minutes |
| Halving interval | 210,000 blocks |
| Consensus | Proof of Work |
| Intended GPU algorithm | KAWPOW (not implemented) |

## Proposed issuance model

The design proposes a 45 ARV block subsidy, halved every 210,000 blocks. At a ten-minute target interval, 210,000 blocks represent approximately four years.

If each era's subsidy is exactly half the previous era and fractional-unit rounding is handled without creating extra supply, the geometric-series target for mining issuance is 18.9 million ARV. Combined with a proposed 2.1 million ARV founder allocation, the intended maximum is 21 million ARV.

The exact integer arithmetic, smallest denomination, subsidy calculation, genesis allocation, and behavior after repeated halvings must be implemented and covered by deterministic consensus test vectors before this schedule can be considered final.

## Founder allocation disclosure

The current proposal reserves 10% of the maximum supply (2.1 million ARV) for the founder allocation. This is a proposed allocation, not proof that coins have been created, distributed, locked, vested, or placed in a wallet. A final specification should publish the genesis allocation, destination, vesting or lockup policy (if any), and independent verification procedure before launch.

## Mining and rewards

ARVION intends to explore GPU-based Proof-of-Work mining using KAWPOW. KAWPOW has not yet been implemented, integrated, or validated in this repository. There is no live network difficulty, block reward payment, miner, pool, or mining-income data.

Do not buy hardware, pay a third party, or make financial decisions based on the proposed ARVION mining design.

## No price or return promises

ARVION has no verified exchange listing, market price, liquidity, or operating history. The project makes no promises about future value, profit, passive income, or investment returns. A capped supply does not guarantee demand or price appreciation.

## Changes and governance

The monetary policy should be versioned, reviewed publicly, and tested before any public testnet. Any change to supply, subsidy, halving, or founder allocation must be documented with rationale and consensus test vectors.

See [the project README](../README.md), [development changelog](../CHANGELOG.md), and [public-testnet roadmap](https://github.com/amini89/ARVION-Core/issues/4).
