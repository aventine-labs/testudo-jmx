# Changelog

All notable changes to `testudo-jmx` are documented in this file.

## [2.0.0] - 2026-12-23

### Changed
- Completed full migration from the v1.0.0 Go prototype to a single sub-1 MB (`~968 KiB`) native C++20 execution engine (`0` Go runtime symbols, `0` JVM garbage collection pauses).
- Reduced peak resident memory (`VmRSS`) on the `384` VU breaking-point benchmark to `5.6 MB` (`32.8x` lower than OpenJDK 27's `183.4 MB`), OS threads to `9` (`48.7x` fewer than `438`), and `p99` latency to `0.26 ms` (`46.8x` lower than `12.33 ms`).
- Added standalone Linux and macOS OpenSSL 3 auto-detection to `Makefile` for clean-room builds outside the monorepo.

### Added
- 4 zero-shared-code C++20 `ASan+UBSan` + `-O3` differential verification oracles killing `20/20` mutants fail-closed (`M-TBIN-01..05`, `M-JM1..05`, `M-JMH1..05`, `M-GC1..05`).
- 1-command local reproducibility script (`bench/reproduce_native_vs_jvm.sh`).
- SHA-pinned GitHub Actions CI, multi-OS release packaging (`SHA256SUMS`), and OpenSSF Scorecard workflows.
- `PATENT_BOUNDARY_AUDIT.md`, `SECURITY.md`, and `CONTRIBUTING.md`.

## [1.0.0] - 2026-10-12

### Added
- Initial Apache JMeter `.jmx` drop-in runner, 17-column JTL output, static HTML report generation, and 14-tier Magento 2 head-to-head benchmark suite.
