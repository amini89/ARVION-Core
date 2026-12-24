# Contributing to ARVION

Thank you for considering a contribution to ARVION. The project is an experimental, pre-launch cryptocurrency and Proof-of-Work blockchain research codebase. Contributions should improve correctness, reproducibility, security, documentation, or developer experience.

## Before opening an issue

- Search existing issues and pull requests.
- State the exact branch or commit you tested.
- Include your operating system, compiler, CMake version, and reproducible steps.
- For protocol proposals, explain compatibility, security impact, and test coverage.

## Development setup

Requirements:
- CMake 3.20 or newer
- A C++20-compatible compiler
- Git

Build and run tests:

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --parallel
ctest --test-dir build --output-on-failure
```

## Pull request expectations

1. Keep changes focused and explain the design.
2. Add or update tests for behavior changes.
3. Run the full test suite locally.
4. Update protocol documentation and changelog when behavior or wire format changes.
5. Do not describe planned features as implemented.
6. Do not add claims about mining profitability, token price, guaranteed returns, or launch dates.

## Security-sensitive changes

Consensus, cryptography, transaction validation, wallet/key handling, and peer authentication require careful review and adversarial tests. Do not introduce custom cryptographic primitives. Never commit private keys, seed phrases, credentials, or personal data.

## Project maturity

ARVION is not production-ready. A passing CI run verifies only the tested build and test suite; it is not a security audit or a guarantee of network safety.
