# ARVION block header format — draft v0.12

This document specifies the current in-repository block-header byte layout. It is a serialization draft only, not a complete consensus specification.

## Fixed-width header

A header is exactly 96 bytes. All integer fields are unsigned and little-endian.

| Offset | Length | Field | Description |
|---:|---:|---|---|
| 0 | 4 | version | Header format version; currently 1 |
| 4 | 8 | height | Zero-based block height |
| 12 | 8 | timestamp | Unix timestamp in seconds; zero is structurally invalid |
| 20 | 32 | previous_block_hash | All zero only for height zero |
| 52 | 32 | merkle_root | Reserved for the future transaction commitment implementation |
| 84 | 8 | nonce | Nonce field; no mining semantics are implemented yet |
| 92 | 4 | compact_target | Reserved; target encoding and difficulty rules are not defined |

## Structural checks currently implemented

- Header version must equal 1.
- Timestamp must be nonzero.
- A height-zero header must have an all-zero previous-block hash.
- A non-genesis header must have a nonzero previous-block hash.
- Decoder accepts exactly 96 bytes and rejects shorter or longer input.

These checks do not establish that a block is valid under consensus. Contextual checks such as parent existence, height continuity, timestamp median rules, target bounds, and transaction commitments are not implemented.

## Hashing and Proof of Work

The serializer intentionally does not calculate a block ID or proof-of-work digest. ARVION's intended mining algorithm is KAWPOW, but it has not been integrated. The project must decide and specify the exact header-hash construction, byte order, KAWPOW input, target comparison, and algorithm/version activation before mining or consensus validation can be implemented.

The `compact_target` field is reserved and must not be interpreted as a working Bitcoin-style difficulty encoding.

## Genesis block

This format does not define a genesis header, genesis timestamp, genesis hash, founder allocation transaction, or genesis state. Those parameters require a separate reviewed specification and reproducible test vectors.

## Compatibility

Changing field order, width, endianness, or interpretation changes the serialized header and must be treated as a consensus-breaking format change. Any deployed test network would need an explicit versioning or activation plan.
