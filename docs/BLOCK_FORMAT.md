# ARVION block header, body, coinbase, and genesis format — draft v0.22

This document specifies experimental block data, coinbase, and genesis rules. It is not a complete consensus specification and does not activate Proof of Work or a public network.

## Header and body

The fixed header remains 96 bytes, with little-endian integer fields:

| Offset | Size | Field |
|---:|---:|---|
| 0 | 4 | version |
| 4 | 8 | height |
| 12 | 8 | timestamp |
| 20 | 32 | previous block hash |
| 52 | 32 | Merkle root |
| 84 | 8 | nonce |
| 92 | 4 | compact target (reserved) |

The block body is the header, canonical CompactSize transaction count, and repeated length-prefixed canonical transaction payloads. The current maximum serialized block size is 4 MiB, the transaction-count limit is 100,000, and the per-transaction limit is 1 MiB.

Block ID is SHA256d of the canonical 96-byte header. The block Merkle helper rejects duplicate transaction IDs, mutated trees, and root mismatches.

## Genesis block (v0.22 proposal)

Height zero is a special genesis block, not a mining-reward block:

- It contains exactly one transaction: the founder-allocation coinbase.
- The coinbase has one null-prevout input, final sequence, and an eight-byte little-endian height commitment equal to zero.
- Its total output value must equal exactly 2,100,000 ARV (10% of the 21-million cap).
- It has no transaction fees and no other transactions.
- The output uses the current v1 compressed-secp256k1 locking template.
- The genesis block may connect only to a completely fresh UTXO state. It is immutable and cannot be disconnected through the block-undo API.

`make_genesis_block` creates a candidate from an explicit founder locking script, timestamp, and nonce. Those values determine the Merkle root and block ID. The repository has not selected a founder key/destination, timestamp, nonce, or final genesis hash. A candidate builder is not a finalized network genesis.

The genesis allocation is treated as a coinbase output and is subject to the proposed 100-block maturity rule.

## Mining subsidy schedule

Genesis height zero pays no mining subsidy. Mining starts at height one:

- Heights 1 through 210,000: 45 ARV per block.
- Heights 210,001 through 420,000: 22.5 ARV per block.
- Each following era contains 210,000 mining blocks and halves the subsidy, rounding down to atomic units.

The existing integer schedule still produces 18,899,999.979 ARV in total mining issuance. Adding the exact 2,100,000 ARV genesis founder allocation produces 20,999,999.979 ARV, below the 21-million hard cap. The 0.021 ARV difference remains unissued due to integer round-down.

## Ordinary coinbase transaction format

For heights above zero, exactly one coinbase transaction is required at index zero. It has one null-prevout input, final sequence, and an eight-byte little-endian height commitment. Regular transactions may not use the null-prevout combination. The maximum ordinary coinbase output value is the block subsidy plus fees derived from validated UTXO spends.

## Scope and limitations

The current block connector stages UTXO changes and applies the coinbase plus regular transactions atomically in memory when the caller supplies the expected parent and height. It does not verify proof of work, compact-target encoding, difficulty adjustment, timestamp history, or maintain a canonical active-chain tip. The compact-target field remains reserved.

The founder script, genesis timestamp, nonce, final genesis hash, KAWPOW header commitments, persistent storage, crash recovery, chain selection, and independent consensus review remain open before public testnet use.
