# Security Policy

## Supported Versions

Only the latest release branch (`master`) receives security fixes.

## Reporting a Vulnerability

If you discover a security vulnerability in RPCS4, please report it responsibly:

1. **Do not** open a public issue.
2. Send a report to the maintainers via [Discord](https://discord.gg/rpcs4) or by emailing a maintainer directly.
3. Include as much detail as possible: steps to reproduce, affected versions, and potential impact.
4. Allow the maintainers reasonable time to respond and coordinate a fix.

## Scope

RPCS4 is an emulator that runs user-provided game binaries. The following are **not** considered security vulnerabilities:

- Crashes or undefined behavior caused by malformed PS4 executables (these are emulation bugs)
- Performance issues or resource exhaustion from emulated code
- Issues in third-party dependencies (report them to their respective projects)

We do take seriously any vulnerabilities that could affect the **host system**, such as:

- Buffer overflows in host-side code paths (loader, linker, HLE libraries)
- Path traversal in filesystem emulation
- Arbitrary code execution on the host
- Denial of service via malicious input files (PKG, firmware images)

## Disclosure Policy

- We aim to acknowledge reports within 7 days.
- We will coordinate a fix timeline with the reporter.
- The fix will be included in the next release.
- Public disclosure will occur after the fix is merged or after 90 days, whichever comes first.
