# Testudo-JMX

[![CI](https://github.com/aventine-labs/testudo-jmx/actions/workflows/ci.yml/badge.svg)](https://github.com/aventine-labs/testudo-jmx/actions/workflows/ci.yml)
[![OpenSSF Scorecard](https://api.scorecard.dev/projects/github.com/aventine-labs/testudo-jmx/badge)](https://scorecard.dev/viewer/?uri=github.com/aventine-labs/testudo-jmx)
[![License: Apache-2.0](https://img.shields.io/badge/License-Apache_2.0-blue.svg)](LICENSE)

**Zero-JVM, sub-1 MB native C++20 execution engine for unmodified Apache JMeter (`.jmx`) load test plans.**

Run existing `.jmx` suites with **`32.8x` lower resident memory** (`5.6 MB` vs `183.4 MB`), **`48.7x` fewer OS threads** (`9` vs `438`), **`46.8x` lower p99 tail latency** (`0.26 ms` vs `12.33 ms` under JVM G1GC safepoints), and **`0 B/op`** hot-path heap allocation, using drop-in JMeter CLI flags and standard 17-column `.jtl` output.

```bash
# Build from source (C++20 + OpenSSL 3 libcrypto only; < 2 seconds)
make build

# Execute any existing Apache JMeter .jmx plan headless with standard flags
./bin/testudo-jmx -n -t fixtures/sample_load_test.jmx -l results.jtl -e -o ./report

# Reproduce the Native C++20 vs OpenJDK JMeter breaking-point benchmark on your own machine (< 30s)
./bench/reproduce_native_vs_jvm.sh
```

---

## Why Testudo-JMX v2.0.0 Exists

Apache JMeter is the enterprise standard for `.jmx` load-test plans, but running JMeter inside the HotSpot JVM forces every load generator to pay three compounding taxes:

1. **JVM Heap & Stop-the-World GC Safepoints:** Even modest concurrency profiles consume hundreds of megabytes of `VmRSS` and trigger G1GC evacuation pauses that inject `10-40 ms` synthetic spikes directly into client-observed `p99` latency.
2. **1:1 OS Thread Explosion & False Sharing:** One OS thread per virtual user (`438+` threads at `384` VUs) plus contended property maps and unpadded per-VU variable storage thrash L1d/L3 cache lines across cores.
3. **Hidden Coordinated Omission:** Closed-loop generators mask backend queue dwell latency (`W_q`) during slowdowns unless arrival pacing is tracked independently.

**Testudo-JMX v2.0.0** replaces the entire JVM runtime with a **single ~968 KiB native C++20 binary** (`0` JVM, `0` Go runtime symbols, `0` GC pauses) backed by formally verified Aegis decision kernels (`src/aegis/*.aeg`) compiled deterministically to C++20, ISO C11, and WebAssembly.

*(Historical provenance: v1.0.0 originally prototyped this architecture in Go, reducing RSS to ~20-31 MB vs 228-807 MB on JMeter 5.6.3 against Magento 2; see [docs/wiki/07_HEAD_TO_HEAD_JMETER_BENCHMARK.md](docs/wiki/07_HEAD_TO_HEAD_JMETER_BENCHMARK.md). Version 2.0.0 migrated the entire engine to native C++20 with 64-byte cache-line-aligned arenas, cutting resident memory another `4x` down to `5.6 MB` and eliminating GC pauses entirely.)*

---

## Measured Benchmarks (Reproducible Locally in 30 Seconds)

Measured live on Linux x86_64 (`AMD Zen 5`, `g++ -std=c++20`, `OpenJDK 27` `-XX:+UseG1GC`) via `make test` and `./bench/reproduce_native_vs_jvm.sh`:

### 1. Instant-Response Loopback Breaking-Point Suite (`384` VUs, `2 us` Mock SUT)

| Metric | OpenJDK 27 JMeter Driver | Testudo-JMX v2.0.0 (Native C++20) | Measured Delta |
| :--- | :---: | :---: | :---: |
| **Single Binary Size** | JVM + JMeter (~180+ MB) | **`968 KiB` (`991,648` B)** | `0` JVM / `0` Go runtime |
| **Peak Resident Memory (`VmRSS`)** | `183.4 MB` (`187,776 KB`) | **`5.6 MB` (`5,728 KB`)** | **`32.8x` Lower (`-96.9%`)** |
| **Peak OS Threads (`/proc`)** | `438` OS threads | **`9` OS threads** | **`48.7x` Fewer Threads** |
| **JVM Stop-the-World Safepoints** | `7` pauses (max `3.35 ms`) | **`0` GC safepoints** | **Eliminated** |
| **Client-Observed `p99` Latency** | `12.33 ms` (`12,331,135 ns`) | **`0.26 ms` (`263,582 ns`)** | **`46.8x` Lower `p99`** |

### 2. JMH Hot-Path Variable & Compound Template Evaluation (`256` Concurrent VUs)

Bit-identical 3-way SHA-256 semantic parity (`a523cf195486b0037f82f0010e9ea9c496ba5a004a843234ce46f67901e5856f`) verified across OpenSSL C++20, OpenJDK 27, and Testudo-JMX:

| Workload | OpenJDK 27 Baseline | Testudo-JMX v2.0.0 (`64B` Aligned) | Speedup | Heap Alloc/Op |
| :--- | :---: | :---: | :---: | :---: |
| **`W3_CompoundTemplateEval` (256 VUs)** | `5.95M` ops/s | **`216.68M` ops/s** | **`36.4x` Faster** | `1,455 B/op` vs **`0 B/op`** |
| **False-Sharing Hardware Probe (8T)** | Packed `8B`: `15.16 ms` | **`alignas(64)` `64B`: `1.40 ms`** | **`10.8x` Faster** | Zero L1d cache ping-pong |

### 3. Functional Parity & Fail-Closed Mutant Verification (`make test`)

| Verification Suite | Checks & Mutants | Sanitizer / Build |
| :--- | :--- | :--- |
| **`testudo-binary-port-arch30-oracle`** | `5,000` vectors + `5/5` mutants (`M-TBIN-01..05`: unbounded loop, negated assertion, 4x knee, second-order template injection, Go symbol regression) | `ASan+UBSan` AND `-O3` |
| **`testudo-jmx-arch30-oracle`** | `48/48` `BatchTestLocal.jmx` samplers (`8` Regex, `24` Boundary, `8` JSON extractors) + `100` VU stress + `5/5` mutants (`M-JM1..M-JM5`) | `ASan+UBSan` |
| **`testudo-jmh-arch30-oracle`** | `5,000` vectors + 3-way SHA-256 semantic parity vs OpenJDK + `5/5` mutants (`M-JMH1..M-JMH5`) | `ASan+UBSan` |
| **`testudo-gc-safepoint-arch30-oracle`** | `5,000` vectors + live `/proc` RSS/thread/safepoint verification vs OpenJDK + `5/5` mutants (`M-GC1..M-GC5`) | `ASan+UBSan` |

---

## Core Capabilities

- **Drop-In Headless JMeter CLI Flags:** `-n`, `-t <plan.jmx>`, `-l <results.jtl>`, `-e -o <report_dir>`, `-u <vus>`, `-r <ramp>`, `-d <duration>`, `-k <DEFAULT|FORCE_ON|FORCE_OFF>`, `-recycle`, `-J<key>=<val>`, `-G<key>=<val>`, `-D<key>=<val>`.
- **Full `.jmx` Component Fidelity:** `ThreadGroup`, `HTTPSamplerProxy`, `HeaderManager`, `CookieManager`, `CSVDataSet`, `LoopController`, `TransactionController`, `RegexExtractor`, `BoundaryExtractor`, `JSONPostProcessor`, `ResponseAssertion`, `ConstantTimer`, and nested variable interpolation with second-order injection defense.
- **Zero-Allocation HDR Histogram & Dual-Plane JTL:** Standard 17-column millisecond JTL for existing CI dashboards plus 9-column microsecond-precision CSV sidecar.
- **Aegis Saturation-Knee Auto-Hunter (`-autohunt`):** Built-in Little's Law & Gunther Universal Scalability Law (USL) step-load saturation detector.
- **1-Click Token Auto-Correlation (`-correlate`):** Automatically detects CSRF tokens, JWTs, and session cookies across transaction chains.
- **Static HTML Dashboard (`-e -o ./report`):** Generates a self-contained static latency & throughput report with zero external CDN dependencies.

---

## Installation

### Prebuilt Static-Friendly Binaries (GitHub Releases)

Download the latest binary for Linux (`x86_64` / `aarch64`) or macOS (`arm64`) from [GitHub Releases](https://github.com/aventine-labs/testudo-jmx/releases), verify against `SHA256SUMS`, and run:

```bash
chmod +x testudo-jmx
./testudo-jmx --version
```

### Homebrew (macOS & Linux)

```bash
brew tap aventine-labs/tap
brew install testudo-jmx
```

### Build From Source (Linux / macOS)

Requirements: `g++` or `clang++` with C++20 support, OpenSSL 3 development headers (`libssl-dev` on Debian/Ubuntu, `openssl@3` via Homebrew on macOS), and optional OpenJDK 17+ to run the comparative JVM JMH/GC benchmark suites.

```bash
git clone https://github.com/aventine-labs/testudo-jmx.git
cd testudo-jmx
make build
make test
```

---

## Security, Patent Boundary & License

- **License:** Apache License, Version 2.0 ([LICENSE](LICENSE) and [NOTICE](NOTICE)).
- **Patent & Commercial Firewall:** Independently audited with `NONE` overlap across all 24 filed Aventine Labs LLC USPTO provisional patent applications; see [PATENT_BOUNDARY_AUDIT.md](PATENT_BOUNDARY_AUDIT.md).
- **Security Policy:** See [SECURITY.md](SECURITY.md).
- **Trademark Notice:** *Apache, Apache JMeter, JMeter, and the Apache feather logo are trademarks or registered trademarks of the Apache Software Foundation. Testudo-JMX is an independent clean-room native implementation developed by Aventine Labs LLC and is not affiliated with, endorsed by, or sponsored by the Apache Software Foundation.*
