# ARVION UTXO accounting, authorization, and block connection — draft v0.21

This is an experimental in-memory UTXO implementation. It is not a production node or complete consensus engine.

## Transaction accounting and authorization

- Outpoints are raw transaction-ID and output-index pairs.
- Every input must resolve to an existing unspent coin.
- Duplicate inputs are rejected.
- Input and output sums are bounded by 21,000,000 ARV in atomic units.
- Input value must cover output value; the difference is the fee.
- Coinbase outputs require 100 confirmations under the current proposal.
- Locking scripts are bounded at the UTXO boundary.
- Active transaction IDs and all output outpoints created on the active state remain tracked after spending, preventing txid reuse and historical outpoint recreation.
- The validated transaction path verifies each v1 signature against the actual spent coin before accounting. The accounting-only method remains a low-level primitive and is not transaction validation.

## Atomic block connection (v0.21 draft)

`UtxoSet::connect_block` requires the caller to supply the expected height and previous block hash. It then:

1. Checks the header linkage against those expected values.
2. Enforces canonical block serialization and the 4 MiB block limit.
3. Verifies transaction-ID uniqueness and the Merkle commitment.
4. Validates the single coinbase transaction at index zero and its fixed height commitment.
5. Copies the current in-memory UTXO, txid, outpoint, and revision state into a private staging set.
6. Adds coinbase outputs to the staged set as immature coinbase coins.
7. Validates and applies each regular transaction in block order, verifying signatures and deriving fees from the trusted UTXO state.
8. Enforces the coinbase output ceiling of subsidy plus the derived total fees.
9. Swaps the staged state into the live set only after every check succeeds.

Any failure discards the staged copy and leaves the original state unchanged. This allows ordered same-block dependencies between regular transactions. Spending a coinbase output in the same block is rejected by the 100-block maturity rule.

## Block undo and disconnect

- `BlockUndo` is opaque and bound to the originating UTXO-set owner and exact revision.
- It stores the coinbase transaction identity/outpoints and the per-transaction undo records.
- `disconnect_block` first works on another staged copy, disconnects regular transactions in reverse order, then removes the coinbase outputs and restores the parent revision.
- Cross-set, stale, copied/replayed, and out-of-order block undo records are rejected.
- If any inner undo check fails, the live set is unchanged.

## Remaining limitations

- The caller supplies the expected parent hash and height; this module does not maintain the canonical chain tip or perform fork choice.
- Header timestamp history, median-time-past, future-time limits, compact-target decoding, difficulty adjustment, and proof-of-work verification are not implemented.
- State is in-memory only. Persistent transactional storage, crash recovery, block-index management, chain selection, and reorganization orchestration remain future work.
- No independent consensus audit or public testnet activation has occurred.

`add_coin` remains a trusted initialization hook. It does not validate coin provenance and must not be exposed as an untrusted peer or RPC operation.
