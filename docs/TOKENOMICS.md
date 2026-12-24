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

The current prototype includes deterministic monetary helpers in `include/arvion/consensus/monetary.hpp`. Height zero is reserved for the founder-allocation genesis block and pays no mining subsidy. Mining begins at height one: the first 210,000 mining blocks (heights 1 through 210,000) receive 45 ARV each; the first halving occurs at height 210,001, and each subsequent era contains 210,000 non-genesis mining blocks.

All amounts are represented as integer atomic units (1 ARV = 100,000,000 units). Each halving rounds down to the nearest atomic unit. This avoids floating-point arithmetic and prevents rounding upward from creating excess supply.

With this exact integer rule, the final nonzero era pays 1 atomic unit per block. The following era pays zero. Summing all eras produces **18,899,999.979 ARV** in scheduled mining issuance, leaving **0.021 ARV** of the 18.9 million ARV mining allocation unissued due to integer round-down. Adding the proposed 2.1 million ARV founder allocation gives a maximum scheduled total of **20,999,999.979 ARV**. The 21 million ARV figure is a hard upper cap, not a promise that every atomic unit will be issued.

The v0.22 prototype now applies the special genesis allocation rule in block validation and provides a candidate genesis builder. The builder requires an explicit founder locking script, timestamp, and nonce; those values and the resulting genesis hash have not been finalized. Mining subsidy is zero at height zero and the ordinary reward schedule begins at height one.

## Founder allocation disclosure

The proposal reserves exactly 10% of the maximum supply (2.1 million ARV) for one founder allocation output in the genesis block. The current candidate builder accepts the destination locking script as an explicit input; no founder key or destination has been selected in this repository. The genesis output is treated as coinbase and is subject to the 100-block maturity rule. No coins have been created on a live network, distributed, locked, vested, or placed in a wallet.

## Mining and rewards

ARVION intends to explore GPU-based Proof-of-Work mining using KAWPOW. KAWPOW has not yet been implemented, integrated, or validated in this repository. There is no live network difficulty, block reward payment, miner, pool, or mining-income data.

Do not buy hardware, pay a third party, or make financial decisions based on the proposed ARVION mining design.

## No price or return promises

ARVION has no verified exchange listing, market price, liquidity, or operating history. The project makes no promises about future value, profit, passive income, or investment returns. A capped supply does not guarantee demand or price appreciation.

## Changes and governance

The monetary policy should be versioned, reviewed publicly, and tested before any public testnet. Any change to supply, subsidy, halving, or founder allocation must be documented with rationale and consensus test vectors.

See [the project README](../README.md), [block header format](BLOCK_FORMAT.md), [development changelog](../CHANGELOG.md), and [public-testnet roadmap](https://github.com/amini89/ARVION-Core/issues/4).
