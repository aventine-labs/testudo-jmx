// @doc_ref: DOC-115 | @work_order: AL-DEV-744 | @feature: AL-FEAT-TESTUDO-JMX-BIN
// ==============================================================================
// TESTUDO-JMX WHITE-ROOM NATIVE C++20 SINGLE-BINARY CLI ENTRYPOINT
// Replaces cmd/testudo-jmx/main.go (8.69 MB Go runtime binary) with a zero-GC
// native C++20 ELF binary linked against 4-tier formally verified Aegis kernels.
// Strict Rule 6: Zero em-dashes and zero en-dashes across all source and comments.
// ==============================================================================

#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <iomanip>
#include <iostream>
#include <string>
#include <string_view>
#include <vector>

#include "testudo_jmx_bench_harnesses.hpp"
#include "testudo_jmx_engine.hpp"

namespace {

namespace fs = std::filesystem;

void print_banner() {
  std::cout
      << "\n  _____         _             _         _ __  ____  __\n"
      << " |_   _|__  ___| |_ _   _  __| | ___   | |\\ \\/ /\\ \\/ /\n"
      << "   | |/ _ \\/ __| __| | | |/ _` |/ _ \\  | | \\  /  \\  /\n"
      << "   | |  __/\\__ \\ |_| |_| | (_| | (_) |_| | /  \\  /  \\\n"
      << "   |_|\\___||___/\\__|\\__,_|\\__,_|\\___/(___)_/_/\\_\\/_/\\_\\\n"
      << "   Native Aegis C++20 Execution Engine for Apache JMeter (Apache-2.0)\n"
      << "   Aventine Labs LLC * https://aventinelabs.com\n";
}

void print_usage() {
  print_banner();
  std::cout
      << "\nUsage: testudo-jmx [flags]\n"
      << "  -t <plan.jmx>           Path to Apache JMeter test plan (.jmx)\n"
      << "  -l <results.jtl>        Path to output 17-col JTL + 9-col precision CSV\n"
      << "  -n                      Run in non-GUI headless CLI mode\n"
      << "  -e -o <report_dir>      Generate static HTML dashboard report\n"
      << "  -u <vus>                Override virtual user count (0 = use JMX plan)\n"
      << "  -r <vus_per_sec>        Override virtual user ramp rate in VUs/sec\n"
      << "  -d <duration>           Override duration (e.g. 1s, 30s, 5m, 1h)\n"
      << "  -k <mode>               Keep-Alive mode: DEFAULT | FORCE_ON | FORCE_OFF\n"
      << "  -recycle                Recycle TCP connection pool per loop iteration\n"
      << "  -autohunt               Enable Aegis Z3 saturation-knee step hunter\n"
      << "  -correlate              Run 1-click dynamic token auto-correlation scan\n"
      << "  -J<key>=<val>           Inject global JMeter property (-J, -G, -D)\n"
      << "  --bench-jmh-json        Run 64B zero-alloc JMH hot-path micro-benchmark\n"
      << "  --bench-gc-safepoint-json [gc_log]  Run OpenJDK vs Native breaking-point suite\n"
      << "  --version, -v           Display Testudo-JMX version\n"
      << "  --help, -h              Display this help text\n";
}

bool normalize_flag(std::string_view arg, std::string_view want) {
  return arg == ("-" + std::string(want)) || arg == ("--" + std::string(want));
}

fs::path resolve_self_exe(const char* argv0) {
  std::error_code ec;
  const fs::path proc_self = fs::read_symlink("/proc/self/exe", ec);
  if (!ec && fs::exists(proc_self)) return proc_self;
  const fs::path p = fs::canonical(fs::path(argv0), ec);
  return ec ? fs::path(argv0) : p;
}

fs::path resolve_pkg_root_from_exe(const fs::path& exe_path) {
  if (exe_path.has_parent_path()) {
    const fs::path p1 = exe_path.parent_path().parent_path();
    if (fs::exists(p1 / "bench" / "gc" /
                   "JMeterGcSafepointBreakingPointSim.java")) {
      return p1;
    }
    if (p1.has_parent_path()) {
      const fs::path p2 = p1.parent_path();
      if (fs::exists(p2 / "bench" / "gc" /
                     "JMeterGcSafepointBreakingPointSim.java")) {
        return p2;
      }
    }
  }
  const fs::path cwd = fs::current_path();
  if (fs::exists(cwd / "bench" / "gc" /
                 "JMeterGcSafepointBreakingPointSim.java")) {
    return cwd;
  }
  if (fs::exists(cwd / "packages" / "testudo-jmx" / "bench" / "gc" /
                 "JMeterGcSafepointBreakingPointSim.java")) {
    return cwd / "packages" / "testudo-jmx";
  }
  return cwd;
}

}  // namespace

int main(int argc, char** argv) {
  std::signal(SIGPIPE, SIG_IGN);

  bool show_version = false;
  bool show_help = false;
  bool correlate_only = false;
  bool bench_jmh = false;
  bool bench_gc = false;
  std::string bench_gc_log_path;

  testudo::jmx::RunOptions opts{};
  std::string duration_str;

  for (int i = 1; i < argc; ++i) {
    const std::string arg(argv[i]);
    if (normalize_flag(arg, "help") || normalize_flag(arg, "h")) {
      show_help = true;
      continue;
    }
    if (normalize_flag(arg, "version") || normalize_flag(arg, "v")) {
      show_version = true;
      continue;
    }
    if (arg == "--bench-jmh-json" || arg == "-bench-jmh-json") {
      bench_jmh = true;
      continue;
    }
    if (arg == "--bench-gc-safepoint-json" || arg == "-bench-gc-safepoint-json") {
      bench_gc = true;
      if (i + 1 < argc && argv[i + 1][0] != '-') {
        bench_gc_log_path = argv[++i];
      }
      continue;
    }
    if (arg == "--bench-isolated-keepalive-client" && i + 3 < argc) {
      const std::string addr = argv[++i];
      const int vus = std::atoi(argv[++i]);
      const int iters = std::atoi(argv[++i]);
      return testudo::bench::run_isolated_keepalive_client(addr, vus, iters);
    }

    if (arg.rfind("-J", 0) == 0 || arg.rfind("-G", 0) == 0 ||
        arg.rfind("-D", 0) == 0) {
      std::string kv = arg.substr(2);
      if (kv.empty() && i + 1 < argc && argv[i + 1][0] != '-') {
        kv = argv[++i];
      }
      const size_t eq = kv.find('=');
      if (eq != std::string::npos) {
        testudo::jmx::set_property(testudo::jmx::trim_ascii(kv.substr(0, eq)),
                                   testudo::jmx::trim_ascii(kv.substr(eq + 1)));
      } else if (!kv.empty()) {
        testudo::jmx::set_property(testudo::jmx::trim_ascii(kv), "true");
      }
      continue;
    }

    auto take_next = [&](std::string& dst) -> bool {
      if (i + 1 >= argc) return false;
      dst = argv[++i];
      return true;
    };

    std::string val;
    if (normalize_flag(arg, "t") || normalize_flag(arg, "plan")) {
      if (take_next(val)) opts.plan_file = val;
    } else if (normalize_flag(arg, "l") || normalize_flag(arg, "jtl")) {
      if (take_next(val)) opts.jtl_file = val;
    } else if (normalize_flag(arg, "o")) {
      if (take_next(val)) opts.report_dir = val;
    } else if (normalize_flag(arg, "e")) {
      opts.generate_report = true;
    } else if (normalize_flag(arg, "n")) {
      // Headless mode (default in native CLI)
    } else if (normalize_flag(arg, "u")) {
      if (take_next(val)) opts.override_vus = std::atoi(val.c_str());
    } else if (normalize_flag(arg, "r")) {
      if (take_next(val)) opts.ramp_rate_vus_per_sec = std::atoi(val.c_str());
    } else if (normalize_flag(arg, "d")) {
      if (take_next(val)) duration_str = val;
    } else if (normalize_flag(arg, "k")) {
      if (take_next(val)) opts.keep_alive_mode = val;
    } else if (normalize_flag(arg, "recycle")) {
      opts.recycle_on_iter = true;
    } else if (normalize_flag(arg, "autohunt")) {
      opts.auto_step_hunter = true;
    } else if (normalize_flag(arg, "correlate")) {
      correlate_only = true;
    } else if (normalize_flag(arg, "insecure") ||
               normalize_flag(arg, "subsamples")) {
      // Accepted for JMeter / Testudo CLI compatibility
    } else if (normalize_flag(arg, "mesh-telemetry") ||
               normalize_flag(arg, "gui-host") ||
               normalize_flag(arg, "gui-token") ||
               normalize_flag(arg, "p") ||
               normalize_flag(arg, "prometheus-host") ||
               normalize_flag(arg, "prometheus-port")) {
      (void)take_next(val);
    }
  }

  if (show_help) {
    print_usage();
    return 0;
  }
  if (show_version) {
    std::cout << "Testudo-JMX version " << testudo::jmx::kTestudoVersion
              << " (Aventine Labs LLC)\n"
              << "100% Native Single-Binary Execution Engine for Apache JMeter (.jmx)\n";
    return 0;
  }
  if (bench_jmh) {
    return testudo::bench::run_jmh_microbench_suite_json();
  }
  if (bench_gc) {
    const fs::path self_exe = resolve_self_exe(argv[0]);
    const fs::path pkg_root = resolve_pkg_root_from_exe(self_exe);
    return testudo::bench::run_gc_safepoint_head_to_head_json(
        self_exe, pkg_root, bench_gc_log_path);
  }

  if (opts.plan_file.empty() ||
      opts.plan_file.string().find('\0') != std::string::npos) {
    print_banner();
    std::cout << "Error: Missing test plan argument (-t scenario.jmx).\n"
              << "Run 'testudo-jmx --help' for complete usage instructions.\n";
    return 1;
  }

  if (!duration_str.empty()) {
    bool dok = false;
    opts.override_duration_ms =
        testudo::jmx::parse_duration_to_ms(duration_str, dok);
    if (!dok) {
      std::cerr << "[ERROR] Invalid duration: " << duration_str << "\n";
      return 1;
    }
  }

  print_banner();
  std::cout << "[INIT] Parsing JMX Test Plan: " << opts.plan_file.string()
            << "\n";

  testudo::jmx::JmxTestPlan plan;
  std::string err;
  if (!testudo::jmx::parse_jmx_file(opts.plan_file, plan, err)) {
    std::cerr << "[ERROR] Failed to parse JMX plan: " << err << "\n";
    return 1;
  }

  std::cout << "[PLAN] Loaded: \"" << plan.name << "\" with "
            << plan.thread_groups.size() << " ThreadGroup(s) and "
            << plan.total_sampler_defs() << " Sampler(s)\n";

  if (correlate_only) {
    std::cout << "[ENCLAVE] Invoking Aegis Auto-Correlator...\n";
    const int applied = testudo::jmx::auto_correlate_plan(plan);
    std::cout << "[ENCLAVE] Completed: " << applied
              << " dynamic tokens auto-correlated and wired.\n";
    return 0;
  }

  std::cout << "[RUN] Test started. Keep-Alive: " << opts.keep_alive_mode
            << " | Recycle Iterations: "
            << (opts.recycle_on_iter ? "true" : "false") << "\n";

  testudo::jmx::RunSummary sum{};
  if (!testudo::jmx::execute_test_plan(plan, opts, sum, err)) {
    std::cerr << "[ERROR] Execution failed: " << err << "\n";
    return 1;
  }

  std::cout << "\n=======================================================\n"
            << "             TESTUDO-JMX EXECUTION SUMMARY             \n"
            << "=======================================================\n"
            << "Total Completed Requests: " << sum.total_requests << "\n"
            << "Successful Requests:      " << sum.success_requests << "\n"
            << "Failed Requests:          " << sum.failed_requests << " ("
            << std::fixed << std::setprecision(2) << sum.error_rate_pct
            << "%)\n"
            << "Average Throughput:       " << std::setprecision(1)
            << sum.requests_per_sec << " req/sec\n"
            << "Latency Percentiles:      p50: " << std::setprecision(1)
            << sum.p50_ms << "ms | p90: " << sum.p90_ms
            << "ms | p95: " << sum.p95_ms << "ms | p99: " << sum.p99_ms
            << "ms | Max: " << sum.max_ms << "ms\n";
  if (sum.knee_detected) {
    std::cout << "Saturation Knee Detected: " << sum.knee_vus
              << " Concurrent VUs\n";
  }
  std::cout << "=======================================================\n";
  return 0;
}
