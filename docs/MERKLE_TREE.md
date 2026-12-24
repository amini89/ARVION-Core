# ARVION Merkle tree — draft v0.14

This module defines the deterministic Merkle-root construction over transaction IDs. It is a data-commitment primitive only; it does not validate transactions or blocks.

## Construction

- Each leaf is the raw 32-byte transaction ID returned by the v0.13 transaction-ID function.
- Concatenate each adjacent pair as 64 bytes: left hash followed by right hash.
- Hash each 64-byte pair with SHA256d (SHA-256 applied twice).
- If a level contains an odd number of hashes, duplicate its final hash.
- Repeat until one 32-byte root remains.
- An empty transaction list is invalid. A one-transaction tree returns that transaction ID unchanged.

All hashes are raw digest bytes in the API. Any human-readable hexadecimal byte-order convention must be specified separately.

## Scope and limitations

This module does not construct block bodies, prove transaction inclusion, detect duplicate transaction IDs, validate coinbase placement, or verify a block header's Merkle root. Those checks belong to later block-validation work. The algorithm and its test vectors are consensus-sensitive and must be independently reviewed before testnet use.
