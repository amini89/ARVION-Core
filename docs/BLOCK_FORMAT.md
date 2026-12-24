# ARVION block header, body, and coinbase format — draft v0.20

This document specifies experimental block data and coinbase rules. It is not a complete consensus specification and does not activate block acceptance or Proof of Work.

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

## Coinbase transaction format (v0.20 proposal)

Exactly one coinbase transaction is required, at transaction index zero.

It has exactly one input:

- Previous transaction ID: 32 zero bytes.
- Previous output index: `0xffffffff`.
- Unlocking script: exactly 8 bytes containing the block height as an unsigned little-endian integer.
- Sequence: `0xffffffff`.

The eight-byte fixed-width height commitment is an explicit ARVION proposal; it is not Bitcoin's script-number encoding. It binds the coinbase transaction to the block height and avoids ambiguous integer encodings.

Every other transaction is a regular transaction and may not contain the null-prevout combination (zero transaction ID plus output index `0xffffffff`). A second coinbase-shaped transaction is rejected.

Coinbase outputs must use the current fixed v1 compressed-secp256k1 locking template and remain within the 21-million-ARV monetary range.

## Coinbase reward

The maximum permitted total value of coinbase outputs is:

`block_subsidy(block_height) + total_fees_in_block`

The subsidy comes from the existing integer-only proposed schedule: 45 ARV at height zero, halved every 210,000 blocks, with rounding down in atomic units. `validate_coinbase_reward` accepts a fee total supplied by a future block-connection layer; it does not calculate or trust fees itself. A future connector must derive fees only from fully validated regular transactions and reject arithmetic overflow.

Coinbase outputs may claim less than the maximum. They may not claim more.

## Scope and limitations

The current helpers validate coinbase placement, its fixed height commitment and sequence, null-prevout restrictions, output templates, monetary bounds, and the reward ceiling when given a validated fee total.

They do not yet calculate block fees, apply coinbase outputs to UTXO state, atomically connect or disconnect blocks, validate duplicate spends, check parent-chain linkage/timestamp history, decode compact targets, adjust difficulty, or verify proof of work. These are prerequisites for any public testnet.
