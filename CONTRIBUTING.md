# Contributing to ARVION

ARVION is an experimental independent blockchain research project. Contributions are welcome, but protocol and consensus changes require careful review.

## Before opening a pull request

1. Open or find an issue describing the problem or proposal.
2. Keep changes focused; avoid combining unrelated protocol changes.
3. Add tests for every behavior change.
4. Update the README, protocol specification, and changelog when behavior or wire formats change.
5. Run the full CMake/CTest suite on your platform.
6. Never claim consensus, cryptography, or mining compatibility without reproducible test vectors.

## Development

Requirements: CMake 3.20+ and a C++20 compiler.

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Security-sensitive changes

Do not submit homemade cryptographic primitives. Prefer reviewed, maintained libraries and independent review. Do not deploy experimental branches to public networks or use real funds.

## Pull request checklist

- [ ] Scope and rationale are documented.
- [ ] Tests cover the change.
- [ ] Existing tests pass.
- [ ] Protocol compatibility impact is explained.
- [ ] Security limitations are documented.
