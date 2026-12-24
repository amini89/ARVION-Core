# Changelog

All notable project changes are documented here.

## [Unreleased]

### Added
- v0.23 extends the canonical block header to 128 bytes with a 32-byte KAWPOW mix-hash witness.
- Adds a distinct KAWPOW input/seal hash over version, previous hash, Merkle root, timestamp, compact target, and height, deliberately excluding nonce and mix hash.
- Keeps block identity SHA256d over the complete 128-byte serialized header, committing to both witness fields.
- Adds fixed KAWPOW header-hash vector and tests proving nonce/mix changes do not alter the seal preimage but do alter block identity.

### Limitations
- The KAWPOW verifier/library is not yet integrated. Compact-target decoding, target limits, difficulty adjustment, and timestamp rules remain unspecified.
- The current compact-target field remains a reserved 32-bit value; no block is yet accepted based on a KAWPOW proof.

### Added
- v0.22 genesis builder that creates a single founder-allocation coinbase output from an explicit v1 locking script, timestamp, and nonce.
- Genesis-only validation requiring exactly 2,100,000 ARV, no fees, and no additional transactions; genesis can connect only to a fresh UTXO state and cannot be disconnected.
- Mining subsidy is now zero at height zero; the first 45 ARV mining reward is at height one, and halving intervals count 210,000 non-genesis mining blocks.
- Updated integer emission tests preserving the proposed 20,999,999.979 ARV total scheduled supply.

### Limitations
- The founder locking script, genesis timestamp, nonce, and resulting genesis hash remain unselected; the builder creates a candidate, not a finalized network genesis.
- The compact-target field remains reserved and no proof-of-work is verified.

### Added
- v0.21 staged atomic block connection with expected-height and previous-block-hash checks.
- Full block serialization, unique transaction-ID/Merkle, and coinbase validation before state transition.
- Sequential validation and application of regular transactions against a staged UTXO view, including same-block dependencies and coinbase maturity.
- Fee aggregation from verified UTXO spends and enforcement of coinbase subsidy-plus-fees cap.
- Opaque block undo records and atomic reverse-order block disconnect, including coinbase output removal.
- Tests for successful dependent transactions, wrong parent, overclaiming coinbase, invalid later signature, coinbase maturity, cross-set undo, and full rollback.

### Limitations
- The connector does not yet verify proof of work, difficulty, timestamp history, or maintain a canonical active-chain tip; the caller supplies the expected parent and height.
- State remains in-memory and single-process; persistent storage, crash recovery, chain selection, and independent consensus audit are still required.

### Added
- v0.20 fixed coinbase input format with a null previous outpoint, final sequence, and an eight-byte little-endian block-height commitment.
- Block checks requiring exactly one coinbase transaction at index zero and rejecting null-prevout inputs in regular transactions.
- Coinbase output script/value checks and reward-cap validation against the existing integer subsidy schedule plus caller-supplied validated fees.
- Tests for coinbase placement, height commitment, sequence, null-prevout misuse, output template, and overclaim prevention.

### Limitations
- Fee totals must be computed by a future validated block-connection pass; this helper does not calculate fees or mutate UTXO state.
- Coinbase validation is not yet a full block validator and does not activate block acceptance or PoW.

### Added
- v0.19 canonical block-body encoding: fixed 96-byte header, canonical CompactSize transaction count, and length-prefixed canonical transaction payloads.
- SHA256d block ID over the canonical header bytes.
- Block Merkle commitment validation with duplicate transaction-ID rejection, mutated-tree rejection, and header-root comparison.
- Fixed block serialization and block-ID test vector plus malformed/non-canonical encoding tests.

### Limitations
- This is a block data-format layer only. It does not validate coinbase rules, fees, PoW, difficulty, timestamps against chain history, or atomic UTXO block connection.

### Added
- v0.18 opaque, non-aggregate undo records with private contents and UTXO-set ownership binding.
- Revision-chain checks that permit only reverse-order rollback and reject stale, copied/replayed, cross-set, and post-mutation undo records.
- Active-chain transaction-ID and historical outpoint tracking, preventing transaction-ID reuse and recreation of spent outputs; disconnect removes entries when rolling back that transaction.
- UTXO-boundary locking-script size and value checks, plus tests for dependent transaction rollback and replay protection.

### Limitations
- The UTXO store remains in-memory and single-threaded; `add_coin` is a trusted initialization hook, not a validated block connector.
- No complete block connector, coinbase reward validation, persistence, crash recovery, or consensus activation is included.

### Added
- v0.17 UTXO transaction entry point that resolves all inputs first, verifies each signature against the trusted spent coin, validates every output locking template, and only then commits accounting.
- Atomicity tests for bad signatures on later inputs, missing/duplicate inputs, unsupported outputs, and immature coinbase spends.

### Limitations
- The accounting-only API remains available as a low-level primitive and must not be used as transaction validation.
- Undo records are still caller-mutable; see issue #18 before block connection or reorganization use.

### Design
- Added a v0.16 transaction-authorization design and an initial verifier for the fixed version-1 secp256k1 ECDSA template. The verifier uses SHA256d, compressed public keys, compact low-S signatures, and a per-input signature preimage. It is not yet integrated into block/mempool admission or activated as network consensus.

## [0.15.0] - 2026-12-24

### Added
- In-memory UTXO accounting with outpoint lookup and duplicate-input rejection.
- Bounded input/output value accounting, fee calculation, and 100-block coinbase maturity.
- Reversible transaction application with undo records for future chain reorganizations.

### Limitations
- No script execution, signature validation, lock-time semantics, coinbase creation, persistent storage, or full block validation.

## [0.14.0] - 2026-12-24

### Added
- Deterministic SHA256d Merkle-root construction over transaction IDs.
- Odd-level duplicate-last handling and empty-tree rejection.
- Fixed Merkle-root test vector and single-leaf behavior tests.

### Limitations
- Merkle roots are not yet integrated with block bodies or block validation.
- Transaction validity, duplicate transaction IDs, and coinbase placement remain out of scope.

## [0.13.0] - 2026-12-24

### Added
- Canonical transaction model with bounded input/output vectors and scripts.
- Deterministic little-endian transaction serialization using shortest-form CompactSize integers.
- Strict decoder rejecting malformed, non-canonical, oversized, and trailing data.
- SHA256d transaction identifiers using Windows BCrypt or OpenSSL EVP on non-Windows builds.
- Deterministic transaction-ID test vector and serialization round-trip tests.

### Limitations
- Transaction encoding and IDs are not yet integrated with mempool admission, block bodies, Merkle trees, or chain state.
- Signatures, scripts, UTXO lookup, double-spend prevention, fees, coinbase rules, and monetary validation are not implemented.
- The format is a draft and is not ready for a public testnet.

## [0.12.0] - 2026-12-24

### Added
- Canonical 96-byte block-header data structure and little-endian serialization.
- Strict-size header decoding and structural checks for version, timestamp, and genesis/parent-hash consistency.
- Unit tests for byte offsets, round-trip serialization, malformed lengths, and invalid header states.

### Limitations
- Header serialization does not calculate a block identifier or perform Proof-of-Work.
- Compact target is reserved; difficulty encoding and retarget rules are not defined.
- Merkle-root construction, transaction encoding, full block validation, chain state, and storage remain unimplemented.
- This format is a draft and must be versioned and reviewed before any public testnet.

## [0.11.0] - 2026-12-24

### Added
- Fixed-point ARV monetary constants using 100,000,000 atomic units per ARV.
- Deterministic block subsidy calculation for zero-based heights.
- 210,000-block halving schedule with integer round-down behavior.
- Cumulative mining issuance and proposed supply accounting helpers.
- Boundary and maximum-issuance tests, including the 0.021 ARV unissued rounding remainder.

### Limitations
- Monetary helpers are not yet connected to block validation or a chain state.
- Founder allocation is an accounting parameter only; no genesis block or coin distribution exists.
- Consensus parameters remain a draft and require independent review before testnet use.

## [0.10.0] - 2026-12-24

### Added
- Synchronous `PeerHeartbeat` coordinator joining TCP connections and peer-session state.
- Caller-driven PING scheduling with per-peer outstanding nonce tracking.
- PONG validation and acknowledgement; incoming PING messages receive PONG replies.
- Automatic removal of peers whose outstanding heartbeat exceeds the configured timeout.
- Loopback integration test covering successful PONG and unresponsive-peer removal.

### Limitations
- No background thread or socket polling loop; the application drives the coordinator.
- PING nonce is a process-local counter, not a cryptographic authentication mechanism.
- DNS, TCP connect, and listener accept still have no operation deadlines.

## [0.9.0] - 2026-12-24

### Added
- Bounded `PeerNetwork` that owns up to 64 established TCP peer sockets.
- Per-peer framed send/receive, broadcast, endpoint listing, and removal.
- Configurable socket I/O timeout applied when a connection joins the manager.
- Three-peer loopback integration test.

### Limitations
- Synchronous manager; no background event loop, peer discovery, authentication, heartbeat scheduling, or automatic reconnect.
- DNS, connect, and accept operations remain without deadlines.

## [0.8.0] - 2026-12-24

### Added
- Cross-platform per-socket send and receive timeouts.
- Timeout configuration validation (1 ms to 24 hours).
- Loopback integration test proving a silent peer cannot block receive indefinitely.

### Limitations
- DNS resolution, TCP connect, and listener accept still have no deadlines.
- Timeouts are configured per socket; the heartbeat tracker does not yet schedule PINGs or close connections.

## [0.7.0] - 2026-12-24

### Added
- Bounded peer-session registry (maximum 64 sessions).
- Per-peer outstanding PING nonce tracking and matching PONG acknowledgement.
- Deterministic heartbeat timeout queries and sorted timed-out peer lists.
- Unit tests for capacity, endpoint validation, nonce matching, timeout boundaries, and removal.

## [0.6.0] - 2026-12-24

### Added
- Cross-platform blocking TCP client and listener for IPv4/IPv6.
- Framed message send/receive over TCP with payload-size checks.
- Protocol version, PING, and PONG payload helpers.
- Loopback TCP integration test.
- GitHub Actions build/test matrix for Ubuntu and Windows.

## [0.5.0] - 2026-12-24

### Added
- Initial P2P message framing draft with network magic, command, payload length, and CRC32.
- Peer endpoint registry interface.
- Bounded in-memory mempool interface with duplicate transaction-ID rejection.
- CMake build and test scaffolding.
- P2P protocol draft documentation.

## [0.4.0] - Historical development note
- UTXO and Ed25519 prototype work was described in earlier development notes. Verify source and tests before relying on any previous build claims.
