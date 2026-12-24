# ARVION Merkle tree — draft v0.14

This module computes a deterministic Merkle commitment over raw 32-byte transaction IDs. It is not a transaction or block validator.

## Construction

- Leaves are raw 32-byte transaction IDs.
- Concatenate adjacent hashes as left || right (64 bytes).
- Hash each pair with SHA256d.
- Duplicate the final hash when a level has an odd number of entries.
- Repeat until one 32-byte root remains.
- Empty input and more than 100,000 leaves are rejected.
- A one-leaf tree returns that leaf unchanged.

## Mutation detection

At every existing level, equal adjacent pairs are detected before synthetic odd-leaf duplication. The result carries a `mutated` flag. A block validator must reject a mutated tree: otherwise lists such as [a,b,c] and [a,b,c,c] can produce the same root under duplicate-last construction.

## Hash representation

The API consumes and returns raw digest bytes. Human-readable hexadecimal display order is a separate presentation convention and must not be confused with consensus byte order.

## Scope and limitations

This module does not construct block bodies, prove inclusion, validate transaction IDs, detect all duplicate transactions, validate coinbase placement, or verify a block header's Merkle root. These checks belong in later consensus validation. The algorithm and test vectors require independent review before testnet use.
