# ARVION block header and body format — draft v0.19

This document specifies the experimental block data format. It is not a complete consensus specification and does not activate block acceptance or Proof of Work.

## Header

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

The current structural checks require the supported header version, a nonzero timestamp, a zero previous hash for height zero, and a nonzero previous hash for non-genesis heights. The compact-target field remains reserved: no target encoding, difficulty adjustment, or proof-of-work check is defined.

## Block body wire format

The block is serialized as:

1. The 96-byte canonical header.
2. A canonical CompactSize transaction count.
3. For each transaction in block order:
   - canonical CompactSize transaction-byte length;
   - canonical transaction serialization from `TRANSACTION_FORMAT.md`.

All CompactSize integers must use their shortest representation. Trailing bytes are rejected.

Current resource limits:

- Maximum serialized block size: 4 MiB.
- Maximum transaction count: 100,000.
- Maximum serialized transaction size: 1 MiB.
- Transaction parser limits continue to apply, including script size and element counts.

The transaction order is preserved exactly. This format does not yet assign special coinbase semantics to the first transaction.

## Block ID

The block ID is the raw 32-byte SHA256d digest of the canonical 96-byte header serialization only. The block body is committed indirectly through the header's Merkle-root field. Human-readable hexadecimal display order is a presentation convention and does not alter the raw digest bytes.

## Merkle commitment check

The v0.19 helper computes each transaction ID using the canonical transaction serializer, rejects duplicate transaction IDs within the body, computes the duplicate-last SHA256d Merkle tree, rejects a mutated tree, and compares the resulting root to the header commitment.

This helper checks only transaction identity and the Merkle commitment. It does not validate transaction authorization, input availability, duplicate spends, coinbase placement, block reward, block timestamp rules, target, or proof of work.

## Explicit non-goals

The block format does not yet define:

- Coinbase input/null-outpoint encoding, height commitment, or reward limits.
- Block-wide UTXO state transition and all-or-nothing rollback.
- Block weight beyond the current serialized-byte cap.
- Median-time-past or future timestamp constraints.
- Compact-target decoding, difficulty retargeting, or PoW verification.
- Chain selection, fork choice, persistent storage, or public network activation.

These rules must be specified and tested before any public testnet or mainnet launch.
