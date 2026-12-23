# Contributing to Testudo-JMX

Thank you for helping improve `testudo-jmx`.

## Development Prerequisites

- C++20 compiler (`g++ >= 11` or `clang++ >= 14`)
- OpenSSL 3 development headers (`libssl-dev` / `openssl@3`)
- Optional: OpenJDK 17+ (`javac` / `java`) to run the comparative JVM JMH and GC safepoint verification oracles

## Build & Verify Locally

```bash
make build
make lint
make test
```

## Pull Request Standards

1. All compiler warnings are treated as errors (`-Wall -Wextra -Werror`).
2. New `.jmx` parser or execution features must include a deterministic regression test and a fail-closed mutant check proving the test fails when the feature regresses.
3. Keep external runtime dependencies minimal (`libcrypto` + POSIX threads only); do not introduce JVM, Go, or Python runtime dependencies.
4. Preserve clean-room Apache-2.0 provenance and nominative trademark hygiene.
