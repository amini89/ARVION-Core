# ARVION block header, body, coinbase, genesis, and KAWPOW commitments — draft v0.23

This document specifies experimental block data and KAWPOW header commitments. It is not a complete consensus specification and does not activate Proof of Work or a public network.

## Header and body

The canonical header is now 128 bytes. All integer fields are little-endian.

| Offset | Size | Field |
|---:|---:|---|
| 0 | 4 | version |
| 4 | 8 | height |
| 12 | 8 | timestamp |
| 20 | 32 | previous block hash |
| 52 | 32 | Merkle root |
| 84 | 8 | nonce (64-bit) |
| 92 | 4 | compact target (reserved) |
| 96 | 32 | KAWPOW mix hash |

The body is the header, canonical CompactSize transaction count, and repeated length-prefixed canonical transaction payloads. The current maximum serialized block size is 4 MiB, transaction count is capped at 100,000, and each serialized transaction is capped at 1 MiB.

## Block identity hash

The ARVION block ID is SHA256d over the complete 128-byte header. It therefore commits to the 64-bit nonce and 32-byte mix hash as well as all other header fields. The next block references this identity hash.

This is an explicit ARVION design choice; it is not Ravencoin's exact block-ID construction.

## KAWPOW input/seal hash

KAWPOW needs a stable header input separate from the miner-controlled nonce and mix-hash witness. The v0.23 `compute_kawpow_header_hash` function returns SHA256d over this exact 88-byte preimage:

`version[4] | previous_hash[32] | merkle_root[32] | timestamp[8] | compact_target[4] | height[8]`

The 64-bit nonce and 32-byte mix hash are deliberately excluded and supplied separately to the KAWPOW verifier. Changing nonce or mix hash therefore leaves the seal hash unchanged, but changes the full ARVION block ID.

The field order follows the KAWPOW input convention used by Ravencoin's custom serializer, which omits nonce and mix hash from the input hash. ARVION uses 64-bit timestamp and height fields, so its preimage is not byte-for-byte compatible with Ravencoin's header. The KAWPOW algorithm itself will use the ARVION-specific preimage as input.

## Genesis and coinbase

Height zero remains the founder-allocation genesis block: one coinbase transaction, exactly 2,100,000 ARV, no fees or additional transactions. Mining starts at height one with a 45 ARV subsidy, halving every 210,000 non-genesis mining blocks. The candidate genesis script, timestamp, nonce, and hash remain unselected.

For ordinary blocks, one coinbase transaction must be at index zero and contain the eight-byte little-endian block-height commitment. Coinbase outputs are capped at subsidy plus fees derived from validated UTXO spends.

## KAWPOW integration still required

The repository has not yet integrated a KAWPOW verifier. The upstream C++ API expects an epoch context, block number, 32-byte header hash, 32-byte mix hash, 64-bit nonce, and a 256-bit target boundary. The implementation must verify both the recomputed mix hash and the final digest against the target, using fixed test vectors and explicit byte-order conversions.

The current compact-target field is still reserved. A future consensus change must define canonical compact-target decoding, the PoW limit, target comparison byte order, difficulty adjustment, timestamp constraints, and chain-work calculation before any KAWPOW block is accepted.

No mining or proof-of-work validation is currently active.
