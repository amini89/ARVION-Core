# ARVION transaction format — draft v0.13

This document specifies a deterministic transaction data format and transaction identifier. It is not a complete transaction or consensus validation specification.

## Wire format

All fixed-width integers are unsigned little-endian. The byte sequence is:

1. version: 4 bytes; currently 1
2. input count: CompactSize unsigned integer
3. each input:
   - previous transaction ID: 32 raw digest bytes
   - previous output index: 4 bytes
   - unlocking-script length: CompactSize
   - unlocking-script bytes
   - sequence: 4 bytes
4. output count: CompactSize
5. each output:
   - value: 8 bytes, in atomic ARV units
   - locking-script length: CompactSize
   - locking-script bytes
6. lock time: 4 bytes

CompactSize uses one byte below 253, prefix 253 plus two bytes through 65,535, prefix 254 plus four bytes through 2^32-1, and prefix 255 plus eight bytes above that. Encoders must use the shortest representation; decoders reject non-canonical encodings.

## Bounds and structural rules

- Version must equal 1.
- At least one input and one output are required.
- At most 100,000 inputs and 100,000 outputs are accepted.
- Each script is limited to 100,000 bytes.
- The complete serialized transaction is limited to 1 MiB.
- Decoding requires exact consumption of the input; trailing bytes are rejected.

These are parser/format constraints only. They do not validate signatures, scripts, input existence, double spends, output totals, fees, coinbase rules, lock-time semantics, or monetary limits. Those rules must be specified and tested before transactions are accepted by a node.

## Transaction identifier

The transaction identifier is SHA256(SHA256(canonical serialized transaction)). The API returns the raw 32 digest bytes; a future display convention must specify hexadecimal byte order. The implementation uses the operating system's BCrypt SHA-256 provider on Windows and OpenSSL EVP on other supported platforms. No custom cryptographic primitive is included.

## Scope and compatibility

The v0.13 transaction format is a draft. It is not yet integrated with the mempool, block body, Merkle tree, chain state, wallet, or network protocol. Any change to field order, integer encoding, bounds, or hash construction is consensus-sensitive and requires versioning and test vectors.