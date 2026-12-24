# ARVION UTXO accounting, authorization, and undo model — draft v0.18

This is an experimental in-memory UTXO implementation. It is not a complete block connector or production consensus engine.

## Accounting rules

- Outpoints are raw transaction-ID and output-index pairs.
- Every input must resolve to an existing unspent coin.
- Duplicate inputs are rejected.
- Input and output sums are bounded by 21,000,000 ARV in atomic units.
- Input value must cover output value; the difference is the fee.
- Coinbase outputs require 100 confirmations under the current proposal.
- Locking scripts are bounded by the transaction protocol's maximum script size at the UTXO boundary.
- Active transaction IDs and all output outpoints created on the active state are tracked, including outputs that have since been spent.

## Validated transaction path

`UtxoSet::apply_transaction` is the intended experimental path for an ordinary v1 spend:

1. Checks canonical transaction structure and size.
2. Resolves every input from the local UTXO state.
3. Rejects duplicate or missing inputs and immature coinbase spends.
4. Verifies each input signature against the actual referenced coin using the v0.16 secp256k1 verifier.
5. Validates the fixed v1 output locking template and monetary range.
6. Commits accounting only after all checks pass.

It does not interpret `lock_time` or `sequence`, validate coinbase creation or block rewards, or perform complete block validation.

## Accounting-only primitive

`UtxoSet::apply_transaction_accounting_only` deliberately skips signature and script authorization checks. It is a low-level testing/internal primitive and must not be used as a peer, RPC, mempool, or block-admission path.

## Undo model (v0.18 draft)

- `TransactionUndo` is no longer an aggregate; its contents are private and readable only by `UtxoSet`. Callers can test validity with `is_valid()`, but cannot normally construct or mutate its transaction ID, spent coins, created outputs, or revision metadata.
- Every `UtxoSet` receives a process-local owner identifier. Undo records are bound to that exact set and cannot be consumed by another set.
- Every successful state mutation advances a revision token. Applying a transaction records the parent and resulting revision. Disconnect requires that the record belongs to this set and its resulting revision is the current tip.
- Disconnect restores the parent revision. This makes dependent transactions disconnect only in reverse application order. The next revision counter is monotonic, so a copied or replayed old undo cannot become valid again after a later transaction is applied.
- Trusted `add_coin` mutations also advance the revision and invalidate older undo records, because those mutations have no corresponding undo record.
- Active transaction IDs remain reserved while their transactions are on the active state, even after every output is spent. Disconnect removes that transaction ID from the active set.
- Every output outpoint created on the active state remains recorded after spending. This prevents a trusted insertion from recreating a spent outpoint. Disconnect removes the transaction's created outpoints only when rolling back that transaction.
- Undo validation stages all restoration data before changing live state. It checks set ownership, current revision, transaction identity, output-index ordering, uniqueness, coin ranges, script size, and the presence of the created outputs.

This protects against ordinary caller mutation, cross-set use, stale/replayed records, and out-of-order disconnects. It is not a cryptographic proof against memory corruption or malicious code inside the process. The in-memory implementation is not thread-safe.

## Trusted initialization hook

`UtxoSet::add_coin` is explicitly a trusted initialization hook. It validates value range, script size, and outpoint uniqueness, but it does not prove that the coin was created by a valid block or transaction. It must not be exposed as an untrusted RPC or peer operation.

## Remaining consensus and production work

- A full block connector must validate coinbase placement, subsidy plus fees, duplicate transactions, block-wide spent-output conflicts, timestamps, targets, and proof of work before applying any state changes.
- A persistent database must atomically commit block state and undo data, survive crashes, and support deterministic recovery.
- Chain selection and reorganization must use the reverse-order undo guarantees and be tested across multi-block forks.
- Add fuzzing, fault-injection/allocation-failure tests, resource limits, independent code review, and consensus test vectors before public testnet use.

ARVION remains a pre-launch research prototype. This module is not evidence that a live network or mineable coin exists.
