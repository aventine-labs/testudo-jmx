#!/usr/bin/env bash
set -euo pipefail

# Testudo-JMX v2.0.0 - 1-Command Reproducible Native C++20 vs OpenJDK Benchmark
# Zero external network calls; runs completely locally in < 30 seconds.

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
ROOT_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"
cd "${ROOT_DIR}"

echo "=================================================================="
echo " Testudo-JMX v2.0.0 Reproducible Local Benchmark Suite"
echo "=================================================================="
echo "Host OS    : $(uname -srm)"
if [ -r /proc/cpuinfo ]; then
  echo "CPU Model  : $(awk -F': ' '/model name/{print $2; exit}' /proc/cpuinfo)"
  echo "CPU Cores  : $(nproc)"
fi
echo "Compiler   : $(${CXX:-g++} --version | head -n 1)"
if command -v java >/dev/null 2>&1; then
  echo "JVM        : $(java -version 2>&1 | head -n 1)"
else
  echo "JVM        : not installed (install OpenJDK 17+ to run JVM comparison)"
fi
echo "------------------------------------------------------------------"

echo "[1/3] Building Testudo-JMX native C++20 binary + verification oracles..."
make build-oracle >/dev/null
BIN_BYTES="$(wc -c < bin/testudo-jmx | tr -d ' ')"
echo "      Binary: bin/testudo-jmx (${BIN_BYTES} bytes)"

echo "[2/3] Running JMH Variable & Compound Template Parity Benchmark (256 VUs)..."
if command -v java >/dev/null 2>&1 && command -v javac >/dev/null 2>&1; then
  JMH_OUT="$(./bin/testudo-jmh-arch30-oracle)"
  echo "      ${JMH_OUT}"
else
  ./bin/testudo-jmx --bench-jmh-json
fi

echo "[3/3] Running Instant-Loopback GC/Safepoint Breaking-Point Suite (384 VUs)..."
if command -v java >/dev/null 2>&1 && command -v javac >/dev/null 2>&1; then
  GC_OUT="$(./bin/testudo-gc-safepoint-arch30-oracle)"
  echo "      ${GC_OUT}"
else
  ./bin/testudo-jmx --bench-gc-safepoint-json
fi

echo "------------------------------------------------------------------"
echo "Benchmark reproduction complete. Run 'make test' for full 20/20 mutant verification."
