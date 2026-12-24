# ARVION transaction authorization — proposal v0.16

**Status: initial implementation on PR #17; not an activated network consensus rule.**

This document specifies a deliberately small, fail-closed authorization format. An initial verifier exists on this pull request, but it is not integrated into a complete transaction-validation pipeline and must not be treated as a production consensus rule. Independent review, complete mutation/fuzz tests, and activation/versioning rules remain prerequisites.

## Goals

- Every ordinary input must prove control of the key committed by its referenced UTXO.
- A signature must commit to every transaction input outpoint and sequence, every output, lock time, the current input index, and the exact spent output amount and locking condition.
- Encodings must be unique and bounded. Unknown script versions and malformed encodings fail closed.
- The verifier uses a maintained cryptographic implementation. No custom elliptic-curve or signature code is permitted.

## Proposed cryptographic profile

Candidate profile for review:

- Curve/signature: ECDSA over secp256k1.
- Library: upstream bitcoin-core/secp256k1 (libsecp256k1) v0.8.0, downloaded from the official release archive and pinned in CMake by SHA256 `dd685546f9e717b9adde329acd5a4cd8083d40f710fdb0a603ee5a83f908132b`. The release is upstream-supplied; the archive digest is checked by FetchContent.
- Public key: exactly 33-byte compressed SEC1 encoding; only valid, non-infinity curve points accepted.
- Signature: exactly 64-byte compact r || s encoding. Both scalars must be in the valid range; high-S signatures are rejected (not silently normalized).
- Hash: SHA256d, using the existing platform abstraction only after its test vectors are confirmed.
- No DER signatures, recovery IDs, sighash flags, alternate curves, or implicit fallback formats in version 1.

The initial implementation uses the pinned release archive. Before consensus activation, verify the release signature/checksum independently, review licensing and compiler support, and make dependency updates explicit and reproducible. Do not fetch a floating branch or unpinned tag in a consensus build.

## Version-1 locking and unlocking templates

The v1 implementation intentionally defines a fixed template rather than a general-purpose script virtual machine.

- Locking script: exactly 34 bytes: 0x01 || compressed_public_key[33].
- Unlocking script: exactly 64 bytes: compact ECDSA signature r[32] || s[32].
- The first locking byte is the template version. Any other version, length, key encoding, or unlocking-script length is invalid.
- The public key must parse as a valid secp256k1 point. The signature must parse canonically, use valid non-zero scalars, and be low-S.
- Coinbase authorization is separate and is not covered by this ordinary-spend template.

The key is revealed in the output script. A future privacy-preserving key-hash template would require a separately versioned design and hash-function specification.

## Signature-hash preimage

The signature digest is SHA256d of the following byte sequence. All fixed-width integers are unsigned little-endian; CompactSize uses the canonical shortest encoding already defined by the transaction format.

1. ASCII domain tag bytes ARVION/SIGHASH/V1 (no NUL terminator).
2. Transaction version: u32.
3. Input count: CompactSize.
4. For every input in transaction order:
   - previous transaction ID: 32 raw digest bytes;
   - previous output index: u32;
   - sequence: u32.
   Unlocking scripts are deliberately omitted from this preimage.
5. Output count: CompactSize.
6. For every output in transaction order:
   - value: u64 atomic ARV;
   - locking-script length: CompactSize;
   - locking-script bytes.
7. Transaction lock_time: u32.
8. Current input index: u32.
9. Referenced spent-output value: u64 atomic ARV.
10. Referenced spent-output locking-script length: CompactSize.
11. Referenced spent-output locking-script bytes.

The verifier must obtain the spent output from the UTXO set; it must never trust an amount or locking script supplied by the spending transaction. Input index must be in range. The transaction's canonical structural encoding and all count/size limits must be checked before hashing.

This commits each signature to the complete set of outpoints, sequences, outputs, lock_time, and the specific coin being spent. It intentionally does not commit to any unlocking script, avoiding circular signing. The transaction ID continues to hash the full canonical transaction serialization, including unlocking scripts.

## Validation order

1. Strictly decode and structurally validate the transaction.
2. Resolve every input to an existing UTXO; reject duplicate outpoints.
3. For each input, validate the referenced coin's amount and script bounds.
4. Require the exact version-1 locking/unlocking templates.
5. Parse the compressed public key and compact signature using libsecp256k1.
6. Build the per-input preimage using the resolved coin, calculate SHA256d, and verify the signature.
7. Only after every input succeeds may the accounting layer stage and commit UTXO changes.
8. Reject the entire transaction on any failure. No partial input acceptance.

UTXO accounting success is not transaction validity. Script/signature validation must be a mandatory caller-enforced prerequisite and should ultimately be composed into a single consensus validation API so callers cannot accidentally skip it.

## Required tests before implementation is accepted

- Known-good deterministic key/signature/digest vectors.
- Invalid, zero, out-of-range, and high-S signature scalars.
- Invalid, uncompressed, malformed, and infinity public keys.
- Wrong signature, wrong key, wrong input index, wrong spent amount, and wrong spent script.
- Mutation of every committed field: version, every outpoint/index, every sequence, every output value/script, lock_time, input index, spent amount, and spent script.
- Mutation of unlocking scripts must not change another input's signature digest.
- Unknown template version, wrong lengths, malformed transaction, missing UTXO, duplicate input, and coinbase input.
- Same byte-for-byte vectors on Ubuntu and Windows.
- Fuzzing of key/signature parsers and signature-hash serialization.

## Non-goals and activation restrictions

This proposal does not define coinbase creation, block rewards, lock_time/sequence semantics, mempool policy, address encoding, wallet/key storage, a general script VM, or a complete block consensus engine. No testnet/mainnet activation is authorized by this document.

Any change to this preimage, script template, key/signature encoding, curve, or hash is consensus-sensitive and requires a new version plus explicit activation rules.
