# ARVION UTXO accounting and validated transaction path — draft v0.17

This module contains two distinct entry points. Neither is a complete block-consensus engine.

## Accounting rules

- Outpoints are (raw transaction ID, output index) pairs.
- Every input must reference an existing unspent output.
- Duplicate inputs in one transaction are rejected.
- Input and output sums are bounded by 21,000,000 ARV in atomic units.
- Input value must be greater than or equal to output value; the difference is the fee.
- Coinbase outputs cannot be spent until 100 blocks after their creation height.
- Applying a transaction records spent coins and created outpoints for a future disconnect/reorganization operation.
- State mutation is staged and uses map node transfers to avoid partial changes from ordinary allocation during commit.

## Validated entry point

The v0.17 UtxoSet::apply_transaction method is the intended path for an ordinary v1 spend:

1. Strictly checks the transaction's canonical structural encoding.
2. Resolves every input from the local UTXO set, rejecting missing and duplicate outpoints.
3. Enforces the current coinbase-maturity rule before cryptographic work.
4. Verifies each input signature against the actual referenced Coin using the v0.16 secp256k1 verifier and the per-input SHA256d signature hash.
5. Validates every new output's fixed v1 locking template (version byte plus a valid 33-byte compressed secp256k1 public key) and individual monetary range.
6. Only after every input and output passes does it invoke the low-level accounting commit.

Any failure before the accounting commit leaves the UTXO set and caller-provided undo record unchanged. The method is experimental and has not been independently audited.

## Accounting-only primitive

UtxoSet::apply_transaction_accounting_only deliberately skips signature and script checks. It is retained for isolated accounting tests and trusted internal tooling only. A successful result from this method is not evidence that a transaction is authorized or valid. Do not expose it as a mempool, RPC, peer, or block-admission path.

## Explicit non-goals

Neither entry point currently interprets lock_time or sequence, validates coinbase creation or block rewards, enforces block-wide duplicate transaction rules, connects complete blocks, persists state, or performs chain selection/reorganization. Undo records remain caller-mutable and are not yet bound to an immutable originating state; see issue #18. Do not use this module for public block acceptance until those gaps are resolved.

The in-memory map is a development implementation. A production node needs a crash-safe transactional database, atomic block connect/disconnect, recovery tests, fuzzing, resource limits, and independent consensus review.
