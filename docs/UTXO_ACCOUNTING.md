# ARVION UTXO accounting — draft v0.15

This module is a ledger-accounting primitive, not a complete transaction validator.

## Rules implemented

- Outpoints are (raw transaction ID, output index) pairs.
- Every input must reference an existing unspent output.
- Duplicate inputs in one transaction are rejected.
- Input and output sums are bounded by 21,000,000 ARV in atomic units.
- Input value must be greater than or equal to output value; the difference is the fee.
- Coinbase outputs cannot be spent until 100 blocks after their creation height.
- Applying a transaction records spent coins and created outpoints for a future disconnect/reorganization operation.
- State mutation is staged and uses map node transfers to avoid partial changes from ordinary allocation during commit.

## Explicit non-goals

This version does not execute locking/unlocking scripts, verify signatures, interpret lock_time or sequence, validate coinbase transactions/rewards, enforce block-wide duplicate spends, persist state, or perform chain reorganization. The caller must not treat a successful accounting result as proof that a transaction is valid. Full script and consensus validation must run before this module is used to accept network transactions.

The in-memory map is a development implementation. A production node needs a crash-safe transactional database, atomic block connect/disconnect, recovery tests, and resource limits.
