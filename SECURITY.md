# Security Policy

ARVION is an experimental pre-launch blockchain research project. It is not suitable for real funds or untrusted public networks.

## Reporting a vulnerability

Please do not publish exploitable details in a public issue before maintainers have had a chance to assess the report. Use GitHub's private vulnerability reporting feature if it is enabled for this repository. Otherwise, open a minimal public issue asking for a private reporting channel without including exploit code or sensitive details.

Include:
- Affected commit or branch
- Component and build environment
- Impact and preconditions
- Minimal reproduction steps, if safe to share

Do not include private keys, seed phrases, passwords, or other secrets.

## Scope and limitations

The current codebase is a prototype. Peer authentication, encrypted transport, production consensus, KAWPOW verification, persistent chain storage, and a production wallet are not implemented. Do not assume that a successful CI run means the system has been security audited.

## Supported versions

Only the latest development branch is expected to receive active fixes. There are no production releases or stable networks at this stage.
