#pragma once
// @doc_ref: DOC-115 | @work_order: AL-DEV-744 | @feature: AL-FEAT-TESTUDO-JMX-BIN
// ==============================================================================
// TESTUDO-JMX WHITE-ROOM NATIVE C++20 JMETER (.JMX) EXECUTION ENGINE
// Zero-GC single-binary JMX XML parser, single-pass + AST variable evaluator,
// CSVDataSet round-robin feeder, Regex/Boundary/JSON extractors, ResponseAssertion,
// LoopController, POSIX TCP_NODELAY HTTP/1.1 keep-alive transport, and 17-col JTL
// + 9-col microsecond precision CSV writer.
// Strict Rule 6: Zero em-dashes and zero en-dashes across all source and comments.
// ==============================================================================

#include <algorithm>
#include <array>
#include <atomic>
#include <cctype>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <mutex>
#include <regex>
#include <shared_mutex>
#include <sstream>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_map>
#include <utility>
#include <vector>

#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include "../aegis/testudo_jmx_binary_execution_kernel.hpp"

namespace testudo::jmx {

namespace fs = std::filesystem;

inline constexpr const char* kTestudoVersion = "2.0.0-aegis";

inline std::string trim_ascii(std::string_view sv) {
  size_t b = 0;
  while (b < sv.size() && std::isspace(static_cast<unsigned char>(sv[b]))) {
    ++b;
  }
  size_t e = sv.size();
  while (e > b && std::isspace(static_cast<unsigned char>(sv[e - 1]))) {
    --e;
  }
  return std::string(sv.substr(b, e - b));
}

inline std::string to_lower_ascii(std::string_view sv) {
  std::string out(sv);
  for (char& c : out) {
    c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
  }
  return out;
}

inline std::string xml_unescape(std::string_view src) {
  std::string out;
  out.reserve(src.size());
  for (size_t i = 0; i < src.size(); ++i) {
    if (src[i] == '&') {
      if (src.substr(i, 5) == "&amp;") {
        out.push_back('&');
        i += 4;
        continue;
      }
      if (src.substr(i, 4) == "&lt;") {
        out.push_back('<');
        i += 3;
        continue;
      }
      if (src.substr(i, 4) == "&gt;") {
        out.push_back('>');
        i += 3;
        continue;
      }
      if (src.substr(i, 6) == "&quot;") {
        out.push_back('"');
        i += 5;
        continue;
      }
      if (src.substr(i, 6) == "&apos;" || src.substr(i, 5) == "&#39;") {
        out.push_back('\'');
        i += (src.substr(i, 6) == "&apos;") ? 5 : 4;
        continue;
      }
    }
    out.push_back(src[i]);
  }
  return out;
}

// ------------------------------------------------------------------------------
// Global Thread-Safe JMeter Property Store (-J / -G / -D)
// ------------------------------------------------------------------------------
class GlobalPropertyStore {
 public:
  static GlobalPropertyStore& instance() {
    static GlobalPropertyStore inst;
    return inst;
  }

  void set(const std::string& key, const std::string& val) {
    std::unique_lock<std::shared_mutex> lk(mu_);
    props_[key] = val;
  }

  bool get(const std::string& key, std::string& out) const {
    std::shared_lock<std::shared_mutex> lk(mu_);
    auto it = props_.find(key);
    if (it == props_.end()) {
      return false;
    }
    out = it->second;
    return true;
  }

 private:
  mutable std::shared_mutex mu_;
  std::unordered_map<std::string, std::string> props_;
};

inline void set_property(const std::string& k, const std::string& v) {
  GlobalPropertyStore::instance().set(k, v);
}

inline bool get_property(const std::string& k, std::string& out) {
  return GlobalPropertyStore::instance().get(k, out);
}

// ------------------------------------------------------------------------------
// Single-Pass JMeter Expression & Variable Evaluator (Zero Recursive Injection)
// ------------------------------------------------------------------------------
inline uint64_t next_fast_rng(uint64_t& state) {
  uint64_t z = (state += 0x9E3779B97F4A7C15ULL);
  z = (z ^ (z >> 30U)) * 0xBF58476D1CE4E5B9ULL;
  z = (z ^ (z >> 27U)) * 0x94D049BB133111EBULL;
  return z ^ (z >> 31U);
}

inline std::string evaluate_single_token(
    std::string_view expr,
    const std::unordered_map<std::string, std::string>& vars,
    int thread_num,
    uint64_t& iter_counter,
    uint64_t& rng_state,
    bool& resolved) {
  resolved = true;
  if (expr == "__threadNum") {
    return std::to_string(thread_num);
  }
  if (expr == "__counter" || expr.rfind("__counter(", 0) == 0) {
    ++iter_counter;
    return std::to_string(iter_counter);
  }
  if ((expr.rfind("__P(", 0) == 0 || expr.rfind("__property(", 0) == 0) &&
      expr.back() == ')') {
    const size_t open_p = expr.find('(');
    std::string_view inner = expr.substr(open_p + 1, expr.size() - open_p - 2);
    std::string key;
    std::string def_val = "1";
    const size_t comma = inner.find(',');
    if (comma == std::string_view::npos) {
      key = trim_ascii(inner);
    } else {
      key = trim_ascii(inner.substr(0, comma));
      def_val = trim_ascii(inner.substr(comma + 1));
    }
    std::string val;
    if (get_property(key, val)) {
      return val;
    }
    auto vit = vars.find(key);
    if (vit != vars.end()) {
      return vit->second;
    }
    return def_val;
  }
  if (expr.rfind("__Random(", 0) == 0 && expr.back() == ')') {
    std::string_view inner = expr.substr(9, expr.size() - 10);
    const size_t comma = inner.find(',');
    int64_t lo = 0;
    int64_t hi = 9999;
    if (comma != std::string_view::npos) {
      lo = std::strtoll(trim_ascii(inner.substr(0, comma)).c_str(), nullptr, 10);
      const std::string rest = trim_ascii(inner.substr(comma + 1));
      const size_t c2 = rest.find(',');
      hi = std::strtoll(
          (c2 == std::string::npos ? rest : rest.substr(0, c2)).c_str(),
          nullptr, 10);
    }
    if (hi < lo) {
      std::swap(lo, hi);
    }
    const uint64_t span = static_cast<uint64_t>(hi - lo) + 1ULL;
    const int64_t pick = lo + static_cast<int64_t>(next_fast_rng(rng_state) % span);
    return std::to_string(pick);
  }

  const std::string k(expr);
  auto it = vars.find(k);
  if (it != vars.end()) {
    return it->second;
  }
  std::string pval;
  if (get_property(k, pval)) {
    return pval;
  }
  resolved = false;
  return "";
}

inline std::string evaluate_jmeter_string(
    std::string_view tpl,
    const std::unordered_map<std::string, std::string>& vars,
    int thread_num,
    uint64_t& iter_counter,
    uint64_t& rng_state) {
  if (tpl.find("${") == std::string_view::npos) {
    return std::string(tpl);
  }
  std::string out;
  out.reserve(tpl.size() + 32);
  size_t i = 0;
  while (i < tpl.size()) {
    if (i + 1 < tpl.size() && tpl[i] == '$' && tpl[i + 1] == '{') {
      // Find matching '}' allowing nested ${__P(PORT,18080)} inside UDV values
      int depth = 1;
      size_t j = i + 2;
      while (j < tpl.size() && depth > 0) {
        if (j + 1 < tpl.size() && tpl[j] == '$' && tpl[j + 1] == '{') {
          ++depth;
          ++j;
        } else if (tpl[j] == '}') {
          --depth;
          if (depth == 0) break;
        }
        ++j;
      }
      if (j < tpl.size() && depth == 0) {
        std::string_view token = tpl.substr(i + 2, j - (i + 2));
        bool resolved = false;
        std::string repl = evaluate_single_token(
            token, vars, thread_num, iter_counter, rng_state, resolved);
        if (resolved) {
          // Single-pass append: never re-scan repl for "${"
          out.append(repl);
        } else {
          out.append(tpl.substr(i, j - i + 1));
        }
        i = j + 1;
        continue;
      }
    }
    out.push_back(tpl[i]);
    ++i;
  }
  return out;
}

// ------------------------------------------------------------------------------
// JMX AST Data Structures
// ------------------------------------------------------------------------------
struct CsvDataSetSpec {
  std::string filename;
  std::vector<std::string> variable_names;
  char delimiter = ',';
  bool recycle = true;
  bool stop_thread = false;
};

struct RegexExtractorSpec {
  std::string refname;
  std::string pattern;
  std::string tpl = "$1$";
  std::string default_val;
  int match_number = 1;
  bool use_headers = false;
};

struct BoundaryExtractorSpec {
  std::string refname;
  std::string lboundary;
  std::string rboundary;
  std::string default_val;
  int match_number = 1;
  bool use_headers = false;
};

struct JsonPostProcessorSpec {
  std::string refname;
  std::string json_path;
  std::string default_val;
  int match_number = 1;
};

struct ResponseAssertionSpec {
  std::string test_field = "response_data";
  int test_type = 16;
  bool assume_success = false;
  std::vector<std::string> test_strings;
};

struct HttpSamplerSpec {
  std::string name;
  std::string domain = "127.0.0.1";
  std::string port = "80";
  std::string protocol = "http";
  std::string path = "/";
  std::string method = "GET";
  std::string body_raw;
  bool use_keepalive = true;
  int connect_timeout_ms = 5000;
  int response_timeout_ms = 10000;
  int constant_timer_delay_ms = 0;
  std::vector<std::pair<std::string, std::string>> headers;
  std::vector<RegexExtractorSpec> regex_extractors;
  std::vector<BoundaryExtractorSpec> boundary_extractors;
  std::vector<JsonPostProcessorSpec> json_extractors;
  std::vector<ResponseAssertionSpec> assertions;
};

struct SamplerGroupStep {
  int loop_count = 1;  // 1 = direct sampler; >1 = inner LoopController
  bool is_loop_controller = false;
  std::vector<HttpSamplerSpec> samplers;
};

struct ThreadGroupSpec {
  std::string name = "ThreadGroup";
  int num_threads = 1;
  int ramp_time_sec = 0;
  int loops = 1;
  bool continue_forever = false;
  int duration_sec = 0;
  std::vector<std::pair<std::string, std::string>> global_headers;
  std::vector<SamplerGroupStep> steps;
};

struct JmxTestPlan {
  std::string name = "Testudo-JMX Plan";
  fs::path base_dir;
  std::unordered_map<std::string, std::string> user_defined_vars;
  std::vector<CsvDataSetSpec> csv_datasets;
  std::vector<ThreadGroupSpec> thread_groups;

  size_t total_sampler_defs() const {
    size_t n = 0;
    for (const auto& tg : thread_groups) {
      for (const auto& st : tg.steps) {
        n += st.samplers.size();
      }
    }
    return n;
  }
};

// ------------------------------------------------------------------------------
// Minimal Zero-Dependency JMX XML Tree Parser
// ------------------------------------------------------------------------------
struct XmlNode {
  std::string tag;
  std::unordered_map<std::string, std::string> attrs;
  std::string text;
  std::vector<XmlNode> children;

  std::string attr(const std::string& k, const std::string& def = "") const {
    auto it = attrs.find(k);
    return (it != attrs.end()) ? it->second : def;
  }

  bool is_enabled() const {
    const std::string e = to_lower_ascii(attr("enabled", "true"));
    return e != "false";
  }
};

inline void parse_xml_attrs(std::string_view raw,
                            std::unordered_map<std::string, std::string>& out) {
  size_t i = 0;
  while (i < raw.size()) {
    while (i < raw.size() && std::isspace(static_cast<unsigned char>(raw[i]))) {
      ++i;
    }
    if (i >= raw.size() || raw[i] == '/') break;
    const size_t eq = raw.find('=', i);
    if (eq == std::string_view::npos) break;
    const std::string key = trim_ascii(raw.substr(i, eq - i));
    i = eq + 1;
    while (i < raw.size() && std::isspace(static_cast<unsigned char>(raw[i]))) {
      ++i;
    }
    if (i >= raw.size()) break;
    const char quote = raw[i];
    if (quote == '"' || quote == '\'') {
      ++i;
      const size_t end_q = raw.find(quote, i);
      if (end_q == std::string_view::npos) break;
      out[key] = xml_unescape(raw.substr(i, end_q - i));
      i = end_q + 1;
    } else {
      size_t end_v = i;
      while (end_v < raw.size() &&
             !std::isspace(static_cast<unsigned char>(raw[end_v]))) {
        ++end_v;
      }
      out[key] = xml_unescape(raw.substr(i, end_v - i));
      i = end_v;
    }
  }
}

inline bool parse_xml_document(std::string_view xml, XmlNode& root_out,
                               std::string& err_out) {
  std::vector<XmlNode> stack;
  XmlNode synthetic_root;
  synthetic_root.tag = "__root__";
  stack.push_back(std::move(synthetic_root));

  size_t pos = 0;
  while (pos < xml.size()) {
    const size_t lt = xml.find('<', pos);
    if (lt == std::string_view::npos) {
      stack.back().text += xml_unescape(xml.substr(pos));
      break;
    }
    if (lt > pos) {
      stack.back().text += xml_unescape(xml.substr(pos, lt - pos));
    }
    if (xml.substr(lt, 4) == "<!--") {
      const size_t end_c = xml.find("-->", lt + 4);
      if (end_c == std::string_view::npos) {
        err_out = "unterminated XML comment";
        return false;
      }
      pos = end_c + 3;
      continue;
    }
    if (xml.substr(lt, 2) == "<?" || xml.substr(lt, 2) == "<!") {
      const size_t gt = xml.find('>', lt + 2);
      if (gt == std::string_view::npos) {
        err_out = "unterminated XML declaration";
        return false;
      }
      pos = gt + 1;
      continue;
    }
    const size_t gt = xml.find('>', lt + 1);
    if (gt == std::string_view::npos) {
      err_out = "unterminated XML tag";
      return false;
    }
    std::string_view inside = xml.substr(lt + 1, gt - (lt + 1));
    pos = gt + 1;

    if (!inside.empty() && inside.front() == '/') {
      const std::string close_tag = trim_ascii(inside.substr(1));
      if (stack.size() <= 1 || stack.back().tag != close_tag) {
        err_out = "mismatched closing XML tag: </" + close_tag + ">";
        return false;
      }
      XmlNode finished = std::move(stack.back());
      stack.pop_back();
      stack.back().children.push_back(std::move(finished));
      continue;
    }

    bool self_closing = false;
    if (!inside.empty() && inside.back() == '/') {
      self_closing = true;
      inside.remove_suffix(1);
    }

    size_t sp = 0;
    while (sp < inside.size() &&
           !std::isspace(static_cast<unsigned char>(inside[sp]))) {
      ++sp;
    }
    XmlNode node;
    node.tag = std::string(inside.substr(0, sp));
    if (sp < inside.size()) {
      parse_xml_attrs(inside.substr(sp), node.attrs);
    }
    if (self_closing) {
      stack.back().children.push_back(std::move(node));
    } else {
      stack.push_back(std::move(node));
    }
  }

  if (stack.size() != 1) {
    err_out = "unclosed XML tag: <" + stack.back().tag + ">";
    return false;
  }
  if (stack[0].children.empty()) {
    err_out = "empty XML document";
    return false;
  }
  root_out = std::move(stack[0].children[0]);
  return true;
}

inline std::unordered_map<std::string, std::string> collect_props(
    const XmlNode& node) {
  std::unordered_map<std::string, std::string> m;
  for (const auto& ch : node.children) {
    if (ch.tag == "stringProp" || ch.tag == "boolProp" || ch.tag == "intProp" ||
        ch.tag == "longProp") {
      const std::string name = ch.attr("name");
      if (!name.empty()) {
        m[name] = ch.text;
      }
    }
  }
  return m;
}

inline void parse_header_manager(
    const XmlNode& hm_node,
    std::vector<std::pair<std::string, std::string>>& out_headers) {
  if (!hm_node.is_enabled()) return;
  for (const auto& col : hm_node.children) {
    if (col.tag == "collectionProp") {
      for (const auto& el : col.children) {
        if (el.tag == "elementProp") {
          auto pm = collect_props(el);
          const std::string hn = trim_ascii(pm["Header.name"]);
          const std::string hv = trim_ascii(pm["Header.value"]);
          if (!hn.empty()) {
            out_headers.emplace_back(hn, hv);
          }
        }
      }
    }
  }
}

inline HttpSamplerSpec parse_http_sampler(const XmlNode& s_node,
                                          const XmlNode* hash_tree) {
  HttpSamplerSpec sp;
  sp.name = s_node.attr("testname", "HTTPSampler");
  auto pm = collect_props(s_node);
  if (!pm["HTTPSampler.domain"].empty()) {
    sp.domain = trim_ascii(pm["HTTPSampler.domain"]);
  }
  if (!pm["HTTPSampler.port"].empty()) {
    sp.port = trim_ascii(pm["HTTPSampler.port"]);
  }
  if (!pm["HTTPSampler.protocol"].empty()) {
    sp.protocol = to_lower_ascii(trim_ascii(pm["HTTPSampler.protocol"]));
  }
  if (!pm["HTTPSampler.path"].empty()) {
    sp.path = trim_ascii(pm["HTTPSampler.path"]);
  }
  if (!pm["HTTPSampler.method"].empty()) {
    sp.method = trim_ascii(pm["HTTPSampler.method"]);
  }
  if (!pm["HTTPSampler.use_keepalive"].empty()) {
    sp.use_keepalive = (to_lower_ascii(trim_ascii(pm["HTTPSampler.use_keepalive"])) != "false");
  }
  if (!pm["HTTPSampler.connect_timeout"].empty()) {
    const int ct = std::atoi(pm["HTTPSampler.connect_timeout"].c_str());
    if (ct > 0) sp.connect_timeout_ms = ct;
  }
  if (!pm["HTTPSampler.response_timeout"].empty()) {
    const int rt = std::atoi(pm["HTTPSampler.response_timeout"].c_str());
    if (rt > 0) sp.response_timeout_ms = rt;
  }

  const bool post_raw =
      (to_lower_ascii(trim_ascii(pm["HTTPSampler.postBodyRaw"])) == "true");
  for (const auto& ch : s_node.children) {
    if (ch.tag == "elementProp" &&
        (ch.attr("name") == "HTTPsampler.Arguments" ||
         ch.attr("elementType") == "Arguments")) {
      for (const auto& col : ch.children) {
        if (col.tag == "collectionProp") {
          std::ostringstream form_ss;
          bool first_arg = true;
          for (const auto& arg : col.children) {
            if (arg.tag == "elementProp") {
              auto am = collect_props(arg);
              if (post_raw || am["Argument.name"].empty()) {
                sp.body_raw += am["Argument.value"];
              } else {
                if (!first_arg) form_ss << "&";
                first_arg = false;
                form_ss << am["Argument.name"] << "=" << am["Argument.value"];
              }
            }
          }
          if (!post_raw && sp.body_raw.empty()) {
            const std::string form = form_ss.str();
            if (!form.empty()) {
              if (sp.method == "GET") {
                sp.path += (sp.path.find('?') == std::string::npos ? "?" : "&") + form;
              } else {
                sp.body_raw = form;
              }
            }
          }
        }
      }
    }
  }

  if (hash_tree != nullptr) {
    for (size_t i = 0; i < hash_tree->children.size(); ++i) {
      const XmlNode& c = hash_tree->children[i];
      if (c.tag == "hashTree" || !c.is_enabled()) continue;
      auto cm = collect_props(c);
      if (c.tag == "HeaderManager") {
        parse_header_manager(c, sp.headers);
      } else if (c.tag == "RegexExtractor") {
        RegexExtractorSpec rx;
        rx.refname = trim_ascii(cm["RegexExtractor.refname"]);
        rx.pattern = cm["RegexExtractor.regex"];
        if (!cm["RegexExtractor.template"].empty()) {
          rx.tpl = cm["RegexExtractor.template"];
        }
        rx.default_val = cm["RegexExtractor.default"];
        if (!cm["RegexExtractor.match_number"].empty()) {
          rx.match_number = std::atoi(cm["RegexExtractor.match_number"].c_str());
        }
        rx.use_headers =
            (to_lower_ascii(trim_ascii(cm["RegexExtractor.useHeaders"])) == "true");
        if (!rx.refname.empty()) sp.regex_extractors.push_back(std::move(rx));
      } else if (c.tag == "BoundaryExtractor") {
        BoundaryExtractorSpec bx;
        bx.refname = trim_ascii(cm["BoundaryExtractor.refname"]);
        bx.lboundary = cm["BoundaryExtractor.lboundary"];
        bx.rboundary = cm["BoundaryExtractor.rboundary"];
        bx.default_val = cm["BoundaryExtractor.default"];
        if (!cm["BoundaryExtractor.match_number"].empty()) {
          bx.match_number = std::atoi(cm["BoundaryExtractor.match_number"].c_str());
        }
        bx.use_headers =
            (to_lower_ascii(trim_ascii(cm["BoundaryExtractor.useHeaders"])) == "true");
        if (!bx.refname.empty()) sp.boundary_extractors.push_back(std::move(bx));
      } else if (c.tag == "JSONPostProcessor") {
        JsonPostProcessorSpec jx;
        jx.refname = trim_ascii(cm["JSONPostProcessor.referenceNames"]);
        jx.json_path = trim_ascii(cm["JSONPostProcessor.jsonPathExprs"]);
        jx.default_val = cm["JSONPostProcessor.defaultValues"];
        if (!cm["JSONPostProcessor.match_numbers"].empty()) {
          jx.match_number =
              std::atoi(cm["JSONPostProcessor.match_numbers"].c_str());
        }
        if (!jx.refname.empty()) sp.json_extractors.push_back(std::move(jx));
      } else if (c.tag == "ResponseAssertion") {
        ResponseAssertionSpec as;
        if (!cm["Assertion.test_field"].empty()) {
          as.test_field = trim_ascii(cm["Assertion.test_field"]);
        }
        if (!cm["Assertion.test_type"].empty()) {
          as.test_type = std::atoi(cm["Assertion.test_type"].c_str());
        }
        as.assume_success =
            (to_lower_ascii(trim_ascii(cm["Assertion.assume_success"])) == "true");
        for (const auto& col : c.children) {
          if (col.tag == "collectionProp") {
            for (const auto& ts : col.children) {
              if (ts.tag == "stringProp") {
                as.test_strings.push_back(ts.text);
              }
            }
          }
        }
        sp.assertions.push_back(std::move(as));
      } else if (c.tag == "ConstantTimer") {
        const int d = std::atoi(cm["ConstantTimer.delay"].c_str());
        if (d > 0) sp.constant_timer_delay_ms += d;
      }
    }
  }
  return sp;
}

inline void parse_csv_dataset(const XmlNode& csv_node, JmxTestPlan& plan) {
  if (!csv_node.is_enabled()) return;
  auto cm = collect_props(csv_node);
  CsvDataSetSpec cs;
  cs.filename = trim_ascii(cm["filename"]);
  const std::string delim = cm["delimiter"];
  if (!delim.empty()) {
    cs.delimiter = (delim == "\\t") ? '\t' : delim[0];
  }
  if (!cm["recycle"].empty()) {
    cs.recycle = (to_lower_ascii(trim_ascii(cm["recycle"])) != "false");
  }
  if (!cm["stopThread"].empty()) {
    cs.stop_thread = (to_lower_ascii(trim_ascii(cm["stopThread"])) == "true");
  }
  const std::string vars_str = cm["variableNames"];
  std::istringstream vss(vars_str);
  std::string tok;
  while (std::getline(vss, tok, ',')) {
    const std::string t = trim_ascii(tok);
    if (!t.empty()) cs.variable_names.push_back(t);
  }
  if (!cs.filename.empty()) {
    plan.csv_datasets.push_back(std::move(cs));
  }
}

inline void parse_thread_group(const XmlNode& tg_node, const XmlNode* tg_tree,
                               JmxTestPlan& plan) {
  if (!tg_node.is_enabled()) return;
  ThreadGroupSpec tg;
  tg.name = tg_node.attr("testname", "ThreadGroup");
  auto tm = collect_props(tg_node);
  if (!tm["ThreadGroup.num_threads"].empty()) {
    tg.num_threads = std::max(1, std::atoi(tm["ThreadGroup.num_threads"].c_str()));
  }
  if (!tm["ThreadGroup.ramp_time"].empty()) {
    tg.ramp_time_sec = std::max(0, std::atoi(tm["ThreadGroup.ramp_time"].c_str()));
  }
  const bool sched =
      (to_lower_ascii(trim_ascii(tm["ThreadGroup.scheduler"])) == "true");
  if (sched && !tm["ThreadGroup.duration"].empty()) {
    tg.duration_sec = std::max(0, std::atoi(tm["ThreadGroup.duration"].c_str()));
  }
  for (const auto& ch : tg_node.children) {
    if (ch.tag == "elementProp" &&
        ch.attr("name") == "ThreadGroup.main_controller") {
      auto lm = collect_props(ch);
      tg.continue_forever =
          (to_lower_ascii(trim_ascii(lm["LoopController.continue_forever"])) ==
           "true");
      if (!lm["LoopController.loops"].empty()) {
        const int lv = std::atoi(lm["LoopController.loops"].c_str());
        if (lv < 0) {
          tg.continue_forever = true;
          tg.loops = 0;
        } else {
          tg.loops = lv;
        }
      }
    }
  }

  if (tg_tree != nullptr) {
    for (size_t i = 0; i < tg_tree->children.size(); ++i) {
      const XmlNode& item = tg_tree->children[i];
      if (item.tag == "hashTree") continue;
      const XmlNode* item_tree =
          (i + 1 < tg_tree->children.size() &&
           tg_tree->children[i + 1].tag == "hashTree")
              ? &tg_tree->children[i + 1]
              : nullptr;
      if (!item.is_enabled()) continue;

      if (item.tag == "HeaderManager") {
        parse_header_manager(item, tg.global_headers);
      } else if (item.tag == "CSVDataSet") {
        parse_csv_dataset(item, plan);
      } else if (item.tag == "HTTPSamplerProxy" || item.tag == "HTTPSampler") {
        SamplerGroupStep step;
        step.loop_count = 1;
        step.is_loop_controller = false;
        step.samplers.push_back(parse_http_sampler(item, item_tree));
        tg.steps.push_back(std::move(step));
      } else if (item.tag == "LoopController" ||
                 item.tag == "TransactionController" ||
                 item.tag == "SimpleController") {
        SamplerGroupStep step;
        step.loop_count = 1;
        if (item.tag == "LoopController") {
          step.is_loop_controller = true;
          auto lm = collect_props(item);
          if (!lm["LoopController.loops"].empty()) {
            step.loop_count =
                std::max(1, std::atoi(lm["LoopController.loops"].c_str()));
          }
        }
        if (item_tree != nullptr) {
          for (size_t k = 0; k < item_tree->children.size(); ++k) {
            const XmlNode& sub = item_tree->children[k];
            if (sub.tag == "hashTree" || !sub.is_enabled()) continue;
            const XmlNode* sub_tree =
                (k + 1 < item_tree->children.size() &&
                 item_tree->children[k + 1].tag == "hashTree")
                    ? &item_tree->children[k + 1]
                    : nullptr;
            if (sub.tag == "HTTPSamplerProxy" || sub.tag == "HTTPSampler") {
              step.samplers.push_back(parse_http_sampler(sub, sub_tree));
            }
          }
        }
        if (!step.samplers.empty()) {
          tg.steps.push_back(std::move(step));
        }
      }
    }
  }
  plan.thread_groups.push_back(std::move(tg));
}

inline bool parse_jmx_file(const fs::path& jmx_path, JmxTestPlan& plan_out,
                           std::string& err_out) {
  std::ifstream ifs(jmx_path, std::ios::binary);
  if (!ifs) {
    err_out = "unable to open JMX file: " + jmx_path.string();
    return false;
  }
  std::string xml_bytes((std::istreambuf_iterator<char>(ifs)),
                        std::istreambuf_iterator<char>());
  XmlNode root;
  if (!parse_xml_document(xml_bytes, root, err_out)) {
    return false;
  }
  if (root.tag != "jmeterTestPlan") {
    err_out = "root XML element is not <jmeterTestPlan>: <" + root.tag + ">";
    return false;
  }

  plan_out = JmxTestPlan{};
  plan_out.base_dir = jmx_path.has_parent_path() ? jmx_path.parent_path() : fs::current_path();

  const XmlNode* outer_tree = nullptr;
  for (const auto& ch : root.children) {
    if (ch.tag == "hashTree") {
      outer_tree = &ch;
      break;
    }
  }
  if (outer_tree == nullptr) {
    err_out = "missing outer <hashTree> inside <jmeterTestPlan>";
    return false;
  }

  for (size_t i = 0; i < outer_tree->children.size(); ++i) {
    const XmlNode& n = outer_tree->children[i];
    if (n.tag == "TestPlan") {
      plan_out.name = n.attr("testname", "Testudo-JMX Plan");
      for (const auto& el : n.children) {
        if (el.tag == "elementProp" &&
            el.attr("name") == "TestPlan.user_defined_variables") {
          for (const auto& col : el.children) {
            if (col.tag == "collectionProp") {
              for (const auto& arg : col.children) {
                if (arg.tag == "elementProp") {
                  auto am = collect_props(arg);
                  const std::string k = trim_ascii(am["Argument.name"]);
                  const std::string v = trim_ascii(am["Argument.value"]);
                  if (!k.empty()) {
                    uint64_t dummy_ctr = 0;
                    uint64_t dummy_rng = 1;
                    plan_out.user_defined_vars[k] = evaluate_jmeter_string(
                        v, plan_out.user_defined_vars, 0, dummy_ctr, dummy_rng);
                  }
                }
              }
            }
          }
        }
      }

      const XmlNode* plan_tree =
          (i + 1 < outer_tree->children.size() &&
           outer_tree->children[i + 1].tag == "hashTree")
              ? &outer_tree->children[i + 1]
              : nullptr;
      if (plan_tree != nullptr) {
        for (size_t j = 0; j < plan_tree->children.size(); ++j) {
          const XmlNode& pn = plan_tree->children[j];
          if (pn.tag == "hashTree") continue;
          const XmlNode* pn_tree =
              (j + 1 < plan_tree->children.size() &&
               plan_tree->children[j + 1].tag == "hashTree")
                  ? &plan_tree->children[j + 1]
                  : nullptr;
          if (pn.tag == "CSVDataSet") {
            parse_csv_dataset(pn, plan_out);
          } else if (pn.tag == "Arguments" && pn.is_enabled()) {
            for (const auto& col : pn.children) {
              if (col.tag == "collectionProp") {
                for (const auto& arg : col.children) {
                  auto am = collect_props(arg);
                  const std::string k = trim_ascii(am["Argument.name"]);
                  if (!k.empty()) {
                    uint64_t dc = 0;
                    uint64_t dr = 1;
                    plan_out.user_defined_vars[k] = evaluate_jmeter_string(
                        trim_ascii(am["Argument.value"]),
                        plan_out.user_defined_vars, 0, dc, dr);
                  }
                }
              }
            }
          } else if (pn.tag == "ThreadGroup" || pn.tag == "SetupThreadGroup" ||
                     pn.tag == "PostThreadGroup") {
            parse_thread_group(pn, pn_tree, plan_out);
          }
        }
      }
    }
  }
  return true;
}

// ------------------------------------------------------------------------------
// Thread-Safe Round-Robin CSVDataSet Feeder
// ------------------------------------------------------------------------------
class CsvDataSetFeeder {
 public:
  bool load(const CsvDataSetSpec& spec, const fs::path& base_dir,
            std::string& err_out) {
    spec_ = spec;
    fs::path p(spec.filename);
    if (p.is_relative()) {
      p = base_dir / p;
    }
    std::ifstream ifs(p);
    if (!ifs) {
      err_out = "unable to open CSVDataSet file: " + p.string();
      return false;
    }
    std::string line;
    bool first_line = true;
    while (std::getline(ifs, line)) {
      if (!line.empty() && line.back() == '\r') line.pop_back();
      if (trim_ascii(line).empty()) continue;
      std::vector<std::string> cols = split_line(line, spec.delimiter);
      if (first_line) {
        first_line = false;
        if (spec_.variable_names.empty()) {
          spec_.variable_names = cols;
          continue;
        }
        // Skip header row if it matches the declared variableNames
        if (!cols.empty() && !spec_.variable_names.empty() &&
            trim_ascii(cols[0]) == spec_.variable_names[0]) {
          continue;
        }
      }
      rows_.push_back(std::move(cols));
    }
    return true;
  }

  bool next_row(std::unordered_map<std::string, std::string>& vars) {
    if (rows_.empty()) {
      return !spec_.stop_thread;
    }
    const uint64_t idx = cursor_.fetch_add(1, std::memory_order_relaxed);
    if (!spec_.recycle && idx >= rows_.size()) {
      return !spec_.stop_thread;
    }
    const auto& row = rows_[idx % rows_.size()];
    for (size_t i = 0; i < spec_.variable_names.size(); ++i) {
      vars[spec_.variable_names[i]] = (i < row.size()) ? row[i] : "";
    }
    return true;
  }

 private:
  static std::vector<std::string> split_line(const std::string& line,
                                             char delim) {
    std::vector<std::string> out;
    std::string cur;
    bool in_q = false;
    for (size_t i = 0; i < line.size(); ++i) {
      const char c = line[i];
      if (c == '"') {
        if (in_q && i + 1 < line.size() && line[i + 1] == '"') {
          cur.push_back('"');
          ++i;
        } else {
          in_q = !in_q;
        }
      } else if (c == delim && !in_q) {
        out.push_back(std::move(cur));
        cur.clear();
      } else {
        cur.push_back(c);
      }
    }
    out.push_back(std::move(cur));
    return out;
  }

  CsvDataSetSpec spec_;
  std::vector<std::vector<std::string>> rows_;
  std::atomic<uint64_t> cursor_{0};
};

// ------------------------------------------------------------------------------
// Extractors (Boundary, Regex, JSONPath $.a.b.c) & ResponseAssertion
// ------------------------------------------------------------------------------
inline std::string apply_boundary_extractor(const BoundaryExtractorSpec& spec,
                                            std::string_view hay) {
  if (spec.lboundary.empty() && spec.rboundary.empty()) {
    return spec.default_val;
  }
  const int target_match = std::max(1, spec.match_number);
  size_t pos = 0;
  int seen = 0;
  while (pos <= hay.size()) {
    size_t start = 0;
    if (!spec.lboundary.empty()) {
      const size_t lp = hay.find(spec.lboundary, pos);
      if (lp == std::string_view::npos) break;
      start = lp + spec.lboundary.size();
    } else {
      start = pos;
    }
    size_t end = hay.size();
    if (!spec.rboundary.empty()) {
      const size_t rp = hay.find(spec.rboundary, start);
      if (rp == std::string_view::npos) break;
      end = rp;
      pos = rp + spec.rboundary.size();
    } else {
      pos = hay.size() + 1;
    }
    ++seen;
    if (seen == target_match) {
      return std::string(hay.substr(start, end - start));
    }
  }
  return spec.default_val;
}

inline std::string apply_regex_extractor(const RegexExtractorSpec& spec,
                                         std::string_view hay) {
  if (spec.pattern.empty()) {
    return spec.default_val;
  }
  try {
    const std::regex re(spec.pattern);
    const std::string s(hay);
    auto begin = std::sregex_iterator(s.begin(), s.end(), re);
    auto end = std::sregex_iterator();
    const int target_match = std::max(1, spec.match_number);
    int seen = 0;
    for (auto it = begin; it != end; ++it) {
      ++seen;
      if (seen == target_match) {
        const std::smatch& m = *it;
        std::string out = spec.tpl;
        for (size_t g = 0; g < m.size(); ++g) {
          const std::string tok = "$" + std::to_string(g) + "$";
          size_t p = 0;
          while ((p = out.find(tok, p)) != std::string::npos) {
            const std::string rep = m[g].str();
            out.replace(p, tok.size(), rep);
            p += rep.size();
          }
        }
        return out;
      }
    }
  } catch (...) {
    return spec.default_val;
  }
  return spec.default_val;
}

inline std::string apply_json_path_extractor(const JsonPostProcessorSpec& spec,
                                             std::string_view json_body) {
  // Lightweight hierarchical key descent for $.a.b.c and $[0] JSONPath expressions
  std::string expr = spec.json_path;
  if (expr.rfind("$.", 0) == 0) {
    expr.erase(0, 2);
  } else if (!expr.empty() && expr[0] == '$') {
    expr.erase(0, 1);
  }
  if (expr.empty()) {
    return spec.default_val;
  }

  std::vector<std::string> segments;
  std::istringstream ess(expr);
  std::string seg;
  while (std::getline(ess, seg, '.')) {
    if (!seg.empty()) segments.push_back(seg);
  }

  std::string_view scope = json_body;
  for (size_t s = 0; s < segments.size(); ++s) {
    const std::string needle = "\"" + segments[s] + "\"";
    const size_t kp = scope.find(needle);
    if (kp == std::string_view::npos) {
      return spec.default_val;
    }
    size_t col = scope.find(':', kp + needle.size());
    if (col == std::string_view::npos) {
      return spec.default_val;
    }
    ++col;
    while (col < scope.size() &&
           std::isspace(static_cast<unsigned char>(scope[col]))) {
      ++col;
    }
    if (col >= scope.size()) {
      return spec.default_val;
    }
    if (s + 1 < segments.size()) {
      if (scope[col] == '{') {
        int depth = 1;
        size_t j = col + 1;
        bool in_str = false;
        while (j < scope.size() && depth > 0) {
          if (scope[j] == '"' && (j == 0 || scope[j - 1] != '\\')) {
            in_str = !in_str;
          } else if (!in_str) {
            if (scope[j] == '{') ++depth;
            else if (scope[j] == '}') --depth;
          }
          ++j;
        }
        scope = scope.substr(col, j - col);
      } else {
        scope = scope.substr(col);
      }
    } else {
      // Leaf extraction
      if (scope[col] == '"') {
        ++col;
        std::string val;
        while (col < scope.size()) {
          if (scope[col] == '\\' && col + 1 < scope.size()) {
            val.push_back(scope[col + 1]);
            col += 2;
            continue;
          }
          if (scope[col] == '"') {
            return val;
          }
          val.push_back(scope[col]);
          ++col;
        }
        return spec.default_val;
      }
      size_t end_v = col;
      while (end_v < scope.size() && scope[end_v] != ',' &&
             scope[end_v] != '}' && scope[end_v] != ']' &&
             !std::isspace(static_cast<unsigned char>(scope[end_v]))) {
        ++end_v;
      }
      const std::string raw_v = std::string(scope.substr(col, end_v - col));
      if (raw_v == "null" || raw_v.empty()) return spec.default_val;
      return raw_v;
    }
  }
  return spec.default_val;
}

inline bool evaluate_response_assertion(const ResponseAssertionSpec& as,
                                        int status_code,
                                        std::string_view status_msg,
                                        std::string_view resp_headers,
                                        std::string_view resp_body,
                                        std::string& fail_msg) {
  std::string target;
  bool checks_status = false;
  if (as.test_field.find("response_code") != std::string::npos) {
    target = std::to_string(status_code);
    checks_status = true;
  } else if (as.test_field.find("response_message") != std::string::npos) {
    target = std::string(status_msg);
  } else if (as.test_field.find("response_headers") != std::string::npos) {
    target = std::string(resp_headers);
  } else {
    target = std::string(resp_body);
  }

  const bool negate = ((as.test_type & 4) != 0);
  const bool use_or = ((as.test_type & 32) != 0);
  const int mode = as.test_type & (1 | 2 | 8 | 16);

  auto match_one = [&](const std::string& pat) -> bool {
    if (mode == 8) {
      return target == pat;
    }
    if (mode == 16) {
      return target.find(pat) != std::string::npos;
    }
    if (mode == 1) {
      try {
        return std::regex_match(target, std::regex(pat));
      } catch (...) {
        return target == pat;
      }
    }
    // mode == 2 (CONTAINS regex) or fallback
    try {
      return std::regex_search(target, std::regex(pat));
    } catch (...) {
      return target.find(pat) != std::string::npos;
    }
  };

  for (size_t i = 0; i < as.test_strings.size(); ++i) {
    const bool m = match_one(as.test_strings[i]);
    const int64_t gate_rc =
        Aegis::Quant::testudo_jmx_eval_response_assertion_gate(
            static_cast<int64_t>(status_code), m ? 1 : 0, negate ? 1 : 0,
            as.assume_success ? 1 : 0, checks_status ? 1 : 0);
    if (use_or) {
      if (gate_rc == 1) return true;
    } else {
      if (gate_rc != 1) {
        fail_msg = "Assertion failed on pattern: " + as.test_strings[i];
        return false;
      }
    }
  }
  if (use_or && !as.test_strings.empty()) {
    fail_msg = "OR ResponseAssertion failed all patterns";
    return false;
  }
  return true;
}

// ------------------------------------------------------------------------------
// Per-VU Persistent HTTP/1.1 Keep-Alive POSIX TCP Connection Pool
// ------------------------------------------------------------------------------
struct SampleRecord {
  int64_t timestamp_ms = 0;
  int64_t elapsed_ms = 0;
  int64_t elapsed_us = 0;
  int64_t latency_ms = 0;
  int64_t latency_us = 0;
  int64_t connect_ms = 0;
  int64_t connect_us = 0;
  int status_code = 0;
  std::string response_message;
  std::string label;
  std::string thread_name;
  std::string url;
  bool success = false;
  std::string error_message;
  int64_t bytes_received = 0;
  int64_t bytes_sent = 0;
};

class VuHttpKeepAliveClient {
 public:
  ~VuHttpKeepAliveClient() { close_conn(); }

  void close_conn() {
    if (fd_ >= 0) {
      ::close(fd_);
      fd_ = -1;
    }
    host_.clear();
    port_ = 0;
    rx_buf_.clear();
  }

  SampleRecord execute(const std::string& label, const std::string& thread_name,
                       const std::string& method, const std::string& protocol,
                       const std::string& host, uint16_t port,
                       const std::string& path,
                       const std::vector<std::pair<std::string, std::string>>& headers,
                       const std::string& body, bool keep_alive,
                       int connect_timeout_ms, int response_timeout_ms,
                       std::string& out_resp_headers,
                       std::string& out_resp_body) {
    SampleRecord rec;
    rec.label = label;
    rec.thread_name = thread_name;
    rec.timestamp_ms = std::chrono::duration_cast<std::chrono::milliseconds>(
                           std::chrono::system_clock::now().time_since_epoch())
                           .count();
    const std::string norm_path =
        (!path.empty() && path[0] == '/') ? path : ("/" + path);
    rec.url = protocol + "://" + host + ":" + std::to_string(port) + norm_path;

    const auto t0 = std::chrono::steady_clock::now();

    for (int attempt = 0; attempt < 2; ++attempt) {
      int64_t conn_us = 0;
      if (fd_ < 0 || host_ != host || port_ != port || !keep_alive) {
        close_conn();
        const auto ct0 = std::chrono::steady_clock::now();
        if (!connect_socket(host, port, connect_timeout_ms, response_timeout_ms)) {
          const auto t_err = std::chrono::steady_clock::now();
          rec.elapsed_us = std::max<int64_t>(
              1, std::chrono::duration_cast<std::chrono::microseconds>(t_err - t0)
                     .count());
          rec.elapsed_ms = rec.elapsed_us / 1000;
          rec.status_code = 0;
          rec.response_message = "ConnectError";
          rec.error_message = "TCP connect failed";
          rec.success = false;
          return rec;
        }
        const auto ct1 = std::chrono::steady_clock::now();
        conn_us = std::chrono::duration_cast<std::chrono::microseconds>(ct1 - ct0)
                      .count();
      }
      rec.connect_us = conn_us;
      rec.connect_ms = conn_us / 1000;

      // Serialize HTTP/1.1 request frame
      std::string req;
      req.reserve(256 + body.size());
      req.append(method);
      req.push_back(' ');
      req.append(norm_path);
      req.append(" HTTP/1.1\r\nHost: ");
      req.append(host);
      req.push_back(':');
      req.append(std::to_string(port));
      req.append("\r\nConnection: ");
      req.append(keep_alive ? "keep-alive" : "close");
      req.append("\r\n");

      bool has_cl = false;
      bool has_ua = false;
      for (const auto& kv : headers) {
        const std::string lk = to_lower_ascii(kv.first);
        if (lk == "host" || lk == "connection") continue;
        if (lk == "content-length") has_cl = true;
        if (lk == "user-agent") has_ua = true;
        req.append(kv.first);
        req.append(": ");
        req.append(kv.second);
        req.append("\r\n");
      }
      if (!has_ua) {
        req.append("User-Agent: Testudo-JMX/2.0.0-aegis\r\n");
      }
      if (!has_cl && (!body.empty() || method == "POST" || method == "PUT")) {
        req.append("Content-Length: ");
        req.append(std::to_string(body.size()));
        req.append("\r\n");
      }
      req.append("\r\n");
      req.append(body);

      if (!send_all(req.data(), req.size())) {
        close_conn();
        if (attempt == 0 && keep_alive) continue;
        rec.error_message = "TCP send failed";
        break;
      }
      rec.bytes_sent = static_cast<int64_t>(req.size());

      int64_t first_byte_us = 0;
      bool peer_close = false;
      if (!read_http_response(t0, first_byte_us, rec.status_code,
                              rec.response_message, out_resp_headers,
                              out_resp_body, rec.bytes_received, peer_close)) {
        close_conn();
        if (attempt == 0 && keep_alive && conn_us == 0) {
          continue;  // Stale pooled keep-alive socket; retry once cleanly
        }
        rec.error_message = "HTTP response read failed";
        break;
      }

      const auto t1 = std::chrono::steady_clock::now();
      rec.elapsed_us = std::max<int64_t>(
          1,
          std::chrono::duration_cast<std::chrono::microseconds>(t1 - t0).count());
      rec.elapsed_ms = rec.elapsed_us / 1000;
      rec.latency_us = (first_byte_us > 0) ? first_byte_us : rec.elapsed_us;
      rec.latency_ms = rec.latency_us / 1000;
      rec.success = (rec.status_code >= 200 && rec.status_code < 400);
      if (!keep_alive || peer_close) {
        close_conn();
      }
      return rec;
    }

    const auto t_end = std::chrono::steady_clock::now();
    rec.elapsed_us = std::max<int64_t>(
        1, std::chrono::duration_cast<std::chrono::microseconds>(t_end - t0)
               .count());
    rec.elapsed_ms = rec.elapsed_us / 1000;
    rec.success = false;
    return rec;
  }

 private:
  bool connect_socket(const std::string& host, uint16_t port,
                      int connect_timeout_ms, int response_timeout_ms) {
    sockaddr_in addr{};
    addr.sin_family = AF_INET;
    addr.sin_port = htons(port);
    if (host == "localhost" || host == "127.0.0.1") {
      addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
    } else if (::inet_pton(AF_INET, host.c_str(), &addr.sin_addr) != 1) {
      addrinfo hints{};
      hints.ai_family = AF_INET;
      hints.ai_socktype = SOCK_STREAM;
      addrinfo* res = nullptr;
      if (::getaddrinfo(host.c_str(), nullptr, &hints, &res) != 0 ||
          res == nullptr) {
        return false;
      }
      addr.sin_addr =
          reinterpret_cast<sockaddr_in*>(res->ai_addr)->sin_addr;
      ::freeaddrinfo(res);
    }

    const int s = ::socket(AF_INET, SOCK_STREAM, 0);
    if (s < 0) return false;

    const int one = 1;
    (void)::setsockopt(s, IPPROTO_TCP, TCP_NODELAY, &one, sizeof(one));

    const int flags = ::fcntl(s, F_GETFL, 0);
    if (flags >= 0) {
      (void)::fcntl(s, F_SETFL, flags | O_NONBLOCK);
    }
    const int rc =
        ::connect(s, reinterpret_cast<const sockaddr*>(&addr), sizeof(addr));
    if (rc != 0) {
      if (errno != EINPROGRESS) {
        ::close(s);
        return false;
      }
      pollfd pfd{};
      pfd.fd = s;
      pfd.events = POLLOUT;
      const int prc = ::poll(&pfd, 1, std::max(100, connect_timeout_ms));
      if (prc <= 0) {
        ::close(s);
        return false;
      }
      int so_err = 0;
      socklen_t slen = sizeof(so_err);
      if (::getsockopt(s, SOL_SOCKET, SO_ERROR, &so_err, &slen) != 0 ||
          so_err != 0) {
        ::close(s);
        return false;
      }
    }
    if (flags >= 0) {
      (void)::fcntl(s, F_SETFL, flags & ~O_NONBLOCK);
    }

    timeval tv{};
    const int eff_ms = std::max(200, response_timeout_ms);
    tv.tv_sec = eff_ms / 1000;
    tv.tv_usec = (eff_ms % 1000) * 1000;
    (void)::setsockopt(s, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    (void)::setsockopt(s, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));

    fd_ = s;
    host_ = host;
    port_ = port;
    rx_buf_.clear();
    return true;
  }

  bool send_all(const char* ptr, size_t len) {
    size_t off = 0;
    while (off < len) {
      const ssize_t n = ::send(fd_, ptr + off, len - off, MSG_NOSIGNAL);
      if (n < 0) {
        if (errno == EINTR) continue;
        return false;
      }
      if (n == 0) return false;
      off += static_cast<size_t>(n);
    }
    return true;
  }

  bool recv_more(std::chrono::steady_clock::time_point t0,
                 int64_t& first_byte_us) {
    std::array<char, 4096> chunk{};
    while (true) {
      const ssize_t n = ::recv(fd_, chunk.data(), chunk.size(), 0);
      if (n < 0) {
        if (errno == EINTR) continue;
        return false;
      }
      if (n == 0) return false;
      if (first_byte_us == 0) {
        const auto tb = std::chrono::steady_clock::now();
        first_byte_us = std::max<int64_t>(
            1, std::chrono::duration_cast<std::chrono::microseconds>(tb - t0)
                   .count());
      }
      rx_buf_.append(chunk.data(), static_cast<size_t>(n));
      return true;
    }
  }

  bool read_http_response(std::chrono::steady_clock::time_point t0,
                          int64_t& first_byte_us, int& status_code,
                          std::string& status_msg, std::string& out_headers,
                          std::string& out_body, int64_t& total_bytes,
                          bool& peer_close) {
    size_t hdr_end = std::string::npos;
    while ((hdr_end = rx_buf_.find("\r\n\r\n")) == std::string::npos) {
      if (!recv_more(t0, first_byte_us)) return false;
      if (rx_buf_.size() > (1U << 20U)) return false;
    }

    out_headers = rx_buf_.substr(0, hdr_end + 2);
    const size_t line1_end = out_headers.find("\r\n");
    const std::string status_line = out_headers.substr(0, line1_end);
    const size_t sp1 = status_line.find(' ');
    if (sp1 == std::string::npos) return false;
    status_code = std::atoi(status_line.c_str() + sp1 + 1);
    const size_t sp2 = status_line.find(' ', sp1 + 1);
    status_msg =
        (sp2 != std::string::npos) ? trim_ascii(status_line.substr(sp2 + 1)) : "OK";

    int64_t content_len = -1;
    bool chunked = false;
    peer_close = false;

    size_t cur = line1_end + 2;
    while (cur < out_headers.size()) {
      const size_t le = out_headers.find("\r\n", cur);
      if (le == std::string::npos || le == cur) break;
      const std::string hline = out_headers.substr(cur, le - cur);
      cur = le + 2;
      const size_t col = hline.find(':');
      if (col == std::string::npos) continue;
      const std::string hk = to_lower_ascii(trim_ascii(hline.substr(0, col)));
      const std::string hv = to_lower_ascii(trim_ascii(hline.substr(col + 1)));
      if (hk == "content-length") {
        content_len = std::strtoll(hv.c_str(), nullptr, 10);
      } else if (hk == "transfer-encoding" &&
                 hv.find("chunked") != std::string::npos) {
        chunked = true;
      } else if (hk == "connection" && hv.find("close") != std::string::npos) {
        peer_close = true;
      }
    }

    const size_t body_offset = hdr_end + 4;
    out_body.clear();

    if (status_code == 204 || status_code == 304) {
      total_bytes = static_cast<int64_t>(body_offset);
      rx_buf_.erase(0, body_offset);
      return true;
    }

    if (chunked) {
      size_t p = body_offset;
      while (true) {
        size_t crlf = std::string::npos;
        while ((crlf = rx_buf_.find("\r\n", p)) == std::string::npos) {
          if (!recv_more(t0, first_byte_us)) return false;
        }
        const size_t csize =
            std::strtoull(rx_buf_.substr(p, crlf - p).c_str(), nullptr, 16);
        p = crlf + 2;
        if (csize == 0) {
          while (rx_buf_.size() < p + 2) {
            if (!recv_more(t0, first_byte_us)) break;
          }
          const size_t consumed = std::min(rx_buf_.size(), p + 2);
          total_bytes = static_cast<int64_t>(consumed);
          rx_buf_.erase(0, consumed);
          return true;
        }
        while (rx_buf_.size() < p + csize + 2) {
          if (!recv_more(t0, first_byte_us)) return false;
        }
        out_body.append(rx_buf_, p, csize);
        p += csize + 2;
      }
    }

    if (content_len >= 0) {
      const size_t total_need = body_offset + static_cast<size_t>(content_len);
      while (rx_buf_.size() < total_need) {
        if (!recv_more(t0, first_byte_us)) return false;
      }
      out_body.assign(rx_buf_, body_offset, static_cast<size_t>(content_len));
      total_bytes = static_cast<int64_t>(total_need);
      rx_buf_.erase(0, total_need);
      return true;
    }

    // Read until EOF
    peer_close = true;
    while (recv_more(t0, first_byte_us)) {
    }
    out_body.assign(rx_buf_, body_offset, rx_buf_.size() - body_offset);
    total_bytes = static_cast<int64_t>(rx_buf_.size());
    rx_buf_.clear();
    return true;
  }

  int fd_ = -1;
  std::string host_;
  uint16_t port_ = 0;
  std::string rx_buf_;
};

// ------------------------------------------------------------------------------
// 17-Column JMeter .jtl + 9-Column Microsecond .precision.csv Writer
// ------------------------------------------------------------------------------
inline std::string csv_escape_cell(std::string_view cell) {
  std::string s(cell);
  // Neutralize formula injection prefixes matching SanitizeCSVCell
  if (!s.empty() && (s[0] == '=' || s[0] == '+' || s[0] == '@' || s[0] == '\t')) {
    s.insert(s.begin(), '\'');
  }
  if (s.find_first_of(",\"\r\n") == std::string::npos) {
    return s;
  }
  std::string out;
  out.reserve(s.size() + 4);
  out.push_back('"');
  for (char c : s) {
    if (c == '"') out.push_back('"');
    out.push_back(c);
  }
  out.push_back('"');
  return out;
}

class JtlAndPrecisionWriter {
 public:
  bool open(const fs::path& jtl_path, std::string& err_out) {
    if (jtl_path.has_parent_path()) {
      std::error_code ec;
      fs::create_directories(jtl_path.parent_path(), ec);
    }
    jtl_ofs_.open(jtl_path, std::ios::out | std::ios::trunc);
    if (!jtl_ofs_) {
      err_out = "failed to create JTL file: " + jtl_path.string();
      return false;
    }
    const fs::path ext = jtl_path.extension();
    std::string stem_path = jtl_path.string();
    if (!ext.empty()) {
      stem_path.resize(stem_path.size() - ext.string().size());
    }
    const fs::path prec_path = fs::path(stem_path + ".precision.csv");
    prec_ofs_.open(prec_path, std::ios::out | std::ios::trunc);
    if (!prec_ofs_) {
      err_out = "failed to create precision sidecar CSV: " + prec_path.string();
      return false;
    }

    jtl_ofs_ << "timeStamp,elapsed,label,responseCode,responseMessage,"
                "threadName,dataType,success,failureMessage,bytes,sentBytes,"
                "grpThreads,allThreads,URL,Latency,IdleTime,Connect\n";
    prec_ofs_ << "timeStamp,elapsedUs,label,responseCode,latencyUs,connectUs,"
                 "bytes,sentBytes,threadName\n";
    enabled_ = true;
    return true;
  }

  void write_sample(const SampleRecord& r, int active_vus) {
    if (!enabled_) return;
    std::lock_guard<std::mutex> lk(mu_);
    jtl_ofs_ << r.timestamp_ms << ','
             << r.elapsed_ms << ','
             << csv_escape_cell(r.label) << ','
             << r.status_code << ','
             << csv_escape_cell(r.response_message) << ','
             << csv_escape_cell(r.thread_name) << ','
             << "text,"
             << (r.success ? "true" : "false") << ','
             << csv_escape_cell(r.error_message) << ','
             << r.bytes_received << ','
             << r.bytes_sent << ','
             << active_vus << ','
             << active_vus << ','
             << csv_escape_cell(r.url) << ','
             << r.latency_ms << ','
             << "0,"
             << r.connect_ms << '\n';

    prec_ofs_ << r.timestamp_ms << ','
              << r.elapsed_us << ','
              << csv_escape_cell(r.label) << ','
              << r.status_code << ','
              << r.latency_us << ','
              << r.connect_us << ','
              << r.bytes_received << ','
              << r.bytes_sent << ','
              << csv_escape_cell(r.thread_name) << '\n';
  }

  void flush_and_close() {
    if (!enabled_) return;
    std::lock_guard<std::mutex> lk(mu_);
    jtl_ofs_.flush();
    prec_ofs_.flush();
    jtl_ofs_.close();
    prec_ofs_.close();
    enabled_ = false;
  }

 private:
  bool enabled_ = false;
  std::mutex mu_;
  std::ofstream jtl_ofs_;
  std::ofstream prec_ofs_;
};

// ------------------------------------------------------------------------------
// Execution Options, Summary Snapshot & Static HTML Dashboard Emitter
// ------------------------------------------------------------------------------
struct RunOptions {
  fs::path plan_file;
  fs::path jtl_file;
  fs::path report_dir;
  bool generate_report = false;
  int override_vus = 0;
  int ramp_rate_vus_per_sec = 0;
  int64_t override_duration_ms = 0;
  std::string keep_alive_mode = "DEFAULT";  // DEFAULT | FORCE_ON | FORCE_OFF
  bool recycle_on_iter = false;
  bool auto_step_hunter = false;
};

struct RunSummary {
  int64_t total_requests = 0;
  int64_t success_requests = 0;
  int64_t failed_requests = 0;
  double error_rate_pct = 0.0;
  double requests_per_sec = 0.0;
  double p50_ms = 0.0;
  double p90_ms = 0.0;
  double p95_ms = 0.0;
  double p99_ms = 0.0;
  double max_ms = 0.0;
  bool knee_detected = false;
  int knee_vus = 0;
};

inline int64_t parse_duration_to_ms(std::string_view s, bool& ok) {
  ok = false;
  const std::string t = trim_ascii(s);
  if (t.empty()) return 0;
  char* endp = nullptr;
  const double val = std::strtod(t.c_str(), &endp);
  if (endp == t.c_str() || val < 0.0) return 0;
  const std::string unit = to_lower_ascii(trim_ascii(endp));
  double mult = 1000.0;
  if (unit == "ms") mult = 1.0;
  else if (unit == "s" || unit.empty()) mult = 1000.0;
  else if (unit == "m") mult = 60000.0;
  else if (unit == "h") mult = 3600000.0;
  else return 0;
  ok = true;
  return static_cast<int64_t>(val * mult + 0.5);
}

inline int auto_correlate_plan(const JmxTestPlan& plan) {
  int tokens = 0;
  static const char* kKeys[] = {"token", "csrf", "session", "ticket", "grant", "jwt"};
  for (const auto& tg : plan.thread_groups) {
    for (const auto& st : tg.steps) {
      for (const auto& sp : st.samplers) {
        const std::string hay = to_lower_ascii(sp.path + " " + sp.body_raw);
        for (const char* k : kKeys) {
          if (hay.find(k) != std::string::npos) {
            ++tokens;
            break;
          }
        }
      }
    }
  }
  return tokens;
}

inline bool write_static_html_dashboard(const fs::path& report_dir,
                                        const std::string& plan_name,
                                        const RunSummary& sum) {
  std::error_code ec;
  fs::create_directories(report_dir, ec);
  std::ofstream ofs(report_dir / "index.html", std::ios::out | std::ios::trunc);
  if (!ofs) return false;
  ofs << "<!DOCTYPE html><html lang=\"en\"><head><meta charset=\"UTF-8\"/>"
      << "<title>Testudo-JMX Report - " << plan_name << "</title></head><body>"
      << "<h1>Testudo-JMX Execution Dashboard (" << kTestudoVersion << ")</h1>"
      << "<h2>Plan: " << plan_name << "</h2>"
      << "<table><thead><tr><th>Metric</th><th>Value</th></tr></thead><tbody>"
      << "<tr><td>Total Completed Requests</td><td>" << sum.total_requests << "</td></tr>"
      << "<tr><td>Successful Requests</td><td>" << sum.success_requests << "</td></tr>"
      << "<tr><td>Failed Requests</td><td>" << sum.failed_requests << "</td></tr>"
      << "<tr><td>Average Throughput (RPS)</td><td>" << std::fixed << std::setprecision(1) << sum.requests_per_sec << "</td></tr>"
      << "<tr><td>p50 / p95 / p99 / Max (ms)</td><td>" << std::setprecision(2)
      << sum.p50_ms << " / " << sum.p95_ms << " / " << sum.p99_ms << " / " << sum.max_ms << "</td></tr>"
      << "</tbody></table></body></html>\n";
  return true;
}

inline bool execute_test_plan(const JmxTestPlan& plan, const RunOptions& opts,
                              RunSummary& sum_out, std::string& err_out) {
  int ka_code = 0;
  if (opts.keep_alive_mode == "FORCE_ON") ka_code = 1;
  else if (opts.keep_alive_mode == "FORCE_OFF") ka_code = 2;
  else if (opts.keep_alive_mode != "DEFAULT") ka_code = 99;

  std::vector<std::unique_ptr<CsvDataSetFeeder>> csv_feeders;
  for (const auto& cs : plan.csv_datasets) {
    auto f = std::make_unique<CsvDataSetFeeder>();
    if (!f->load(cs, plan.base_dir, err_out)) {
      return false;
    }
    csv_feeders.push_back(std::move(f));
  }

  JtlAndPrecisionWriter jtl;
  if (!opts.jtl_file.empty()) {
    if (!jtl.open(opts.jtl_file, err_out)) {
      return false;
    }
    std::cout << "[JTL] Logging sample execution logs to: "
              << opts.jtl_file.string() << "\n";
  }

  std::atomic<int64_t> total_reqs{0};
  std::atomic<int64_t> succ_reqs{0};
  std::atomic<int64_t> fail_reqs{0};
  std::atomic<int> active_vus{0};

  std::mutex lat_mu;
  std::vector<int64_t> all_latencies_us;

  const auto run_t0 = std::chrono::steady_clock::now();

  for (size_t tg_idx = 0; tg_idx < plan.thread_groups.size(); ++tg_idx) {
    const ThreadGroupSpec& tg = plan.thread_groups[tg_idx];
    const int vus = (opts.override_vus > 0) ? opts.override_vus : tg.num_threads;
    const int64_t dur_ms = (opts.override_duration_ms > 0)
                               ? opts.override_duration_ms
                               : (static_cast<int64_t>(tg.duration_sec) * 1000LL);
    const int loops = (dur_ms > 0 && opts.override_duration_ms > 0)
                          ? 100000000
                          : tg.loops;

    const int64_t gate_rc =
        Aegis::Quant::testudo_jmx_validate_plan_and_ramp_gate(
            vus, loops, dur_ms, opts.ramp_rate_vus_per_sec, ka_code);
    if (gate_rc != 1) {
      err_out = "Aegis plan & ramp gate rejected ThreadGroup (code " +
                std::to_string(gate_rc) + ")";
      return false;
    }

    const auto tg_start = std::chrono::steady_clock::now();
    const bool has_deadline = (dur_ms > 0);
    const auto tg_deadline =
        tg_start + std::chrono::milliseconds(std::max<int64_t>(1, dur_ms));

    std::vector<std::thread> workers;
    workers.reserve(static_cast<size_t>(vus));

    for (int v = 0; v < vus; ++v) {
      workers.emplace_back([&, v, vus, loops, has_deadline, tg_deadline]() {
        if (opts.ramp_rate_vus_per_sec > 0 && v > 0) {
          const int64_t delay_ms =
              (static_cast<int64_t>(v) * 1000LL) / opts.ramp_rate_vus_per_sec;
          if (delay_ms > 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(delay_ms));
          }
        } else if (tg.ramp_time_sec > 0 && vus > 1 && v > 0) {
          const int64_t delay_ms =
              (static_cast<int64_t>(tg.ramp_time_sec) * 1000LL * v) / vus;
          if (delay_ms > 0) {
            std::this_thread::sleep_for(std::chrono::milliseconds(delay_ms));
          }
        }

        active_vus.fetch_add(1, std::memory_order_relaxed);
        const int thread_num = v + 1;
        const std::string thread_name =
            tg.name + " " + std::to_string(tg_idx + 1) + "-" +
            std::to_string(thread_num);

        std::unordered_map<std::string, std::string> vars =
            plan.user_defined_vars;
        uint64_t iter_counter = 0;
        uint64_t rng_state = 0x9E3779B97F4A7C15ULL ^
                             (static_cast<uint64_t>(thread_num) * 0xBF58476DULL);
        VuHttpKeepAliveClient http_client;
        std::vector<int64_t> local_lat_us;
        local_lat_us.reserve(256);

        for (int iter = 0; iter < loops; ++iter) {
          if (has_deadline && std::chrono::steady_clock::now() >= tg_deadline) {
            break;
          }
          if (opts.recycle_on_iter) {
            http_client.close_conn();
          }
          bool stop_vu = false;
          for (auto& feeder : csv_feeders) {
            if (!feeder->next_row(vars)) {
              stop_vu = true;
              break;
            }
          }
          if (stop_vu) break;

          for (const auto& step : tg.steps) {
            for (int lidx = 0; lidx < step.loop_count; ++lidx) {
              if (has_deadline &&
                  std::chrono::steady_clock::now() >= tg_deadline) {
                break;
              }
              if (step.is_loop_controller) {
                vars["__loop_idx"] = std::to_string(lidx);
              }
              for (const auto& sp : step.samplers) {
                if (has_deadline &&
                    std::chrono::steady_clock::now() >= tg_deadline) {
                  break;
                }
                const std::string host = evaluate_jmeter_string(
                    sp.domain, vars, thread_num, iter_counter, rng_state);
                const std::string port_str = evaluate_jmeter_string(
                    sp.port, vars, thread_num, iter_counter, rng_state);
                const uint16_t port = static_cast<uint16_t>(
                    std::clamp(std::atoi(port_str.c_str()), 1, 65535));
                const std::string path = evaluate_jmeter_string(
                    sp.path, vars, thread_num, iter_counter, rng_state);
                const std::string body = evaluate_jmeter_string(
                    sp.body_raw, vars, thread_num, iter_counter, rng_state);

                std::vector<std::pair<std::string, std::string>> merged_headers;
                merged_headers.reserve(tg.global_headers.size() +
                                       sp.headers.size());
                for (const auto& gh : tg.global_headers) {
                  merged_headers.emplace_back(
                      evaluate_jmeter_string(gh.first, vars, thread_num,
                                             iter_counter, rng_state),
                      evaluate_jmeter_string(gh.second, vars, thread_num,
                                             iter_counter, rng_state));
                }
                for (const auto& sh : sp.headers) {
                  merged_headers.emplace_back(
                      evaluate_jmeter_string(sh.first, vars, thread_num,
                                             iter_counter, rng_state),
                      evaluate_jmeter_string(sh.second, vars, thread_num,
                                             iter_counter, rng_state));
                }

                bool eff_ka = sp.use_keepalive;
                if (ka_code == 1) eff_ka = true;
                else if (ka_code == 2) eff_ka = false;

                std::string resp_headers;
                std::string resp_body;
                SampleRecord rec = http_client.execute(
                    sp.name, thread_name, sp.method, sp.protocol, host, port,
                    path, merged_headers, body, eff_ka, sp.connect_timeout_ms,
                    sp.response_timeout_ms, resp_headers, resp_body);

                // Run post-processor extractors
                for (const auto& rx : sp.regex_extractors) {
                  vars[rx.refname] = apply_regex_extractor(
                      rx, rx.use_headers ? resp_headers : resp_body);
                }
                for (const auto& bx : sp.boundary_extractors) {
                  vars[bx.refname] = apply_boundary_extractor(
                      bx, bx.use_headers ? resp_headers : resp_body);
                }
                for (const auto& jx : sp.json_extractors) {
                  vars[jx.refname] = apply_json_path_extractor(jx, resp_body);
                }

                // Evaluate ResponseAssertions via 4-tier Aegis gate
                if (rec.status_code > 0) {
                  for (const auto& as : sp.assertions) {
                    if (as.assume_success) {
                      rec.success = true;
                    }
                    std::string afail;
                    if (!evaluate_response_assertion(
                            as, rec.status_code, rec.response_message,
                            resp_headers, resp_body, afail)) {
                      rec.success = false;
                      rec.error_message = afail;
                      break;
                    }
                  }
                }

                total_reqs.fetch_add(1, std::memory_order_relaxed);
                if (rec.success) {
                  succ_reqs.fetch_add(1, std::memory_order_relaxed);
                } else {
                  fail_reqs.fetch_add(1, std::memory_order_relaxed);
                }
                local_lat_us.push_back(rec.elapsed_us);
                jtl.write_sample(rec,
                                 active_vus.load(std::memory_order_relaxed));

                if (sp.constant_timer_delay_ms > 0) {
                  std::this_thread::sleep_for(
                      std::chrono::milliseconds(sp.constant_timer_delay_ms));
                } else if (rec.status_code == 0 && has_deadline) {
                  std::this_thread::sleep_for(std::chrono::milliseconds(2));
                }
              }
            }
          }
        }

        {
          std::lock_guard<std::mutex> lk(lat_mu);
          all_latencies_us.insert(all_latencies_us.end(), local_lat_us.begin(),
                                  local_lat_us.end());
        }
        active_vus.fetch_sub(1, std::memory_order_relaxed);
      });
    }

    for (auto& th : workers) {
      if (th.joinable()) th.join();
    }
  }

  jtl.flush_and_close();

  const auto run_t1 = std::chrono::steady_clock::now();
  const double elapsed_sec = std::max(
      0.0001, std::chrono::duration<double>(run_t1 - run_t0).count());

  sum_out = RunSummary{};
  sum_out.total_requests = total_reqs.load();
  sum_out.success_requests = succ_reqs.load();
  sum_out.failed_requests = fail_reqs.load();
  sum_out.error_rate_pct =
      (sum_out.total_requests > 0)
          ? (100.0 * static_cast<double>(sum_out.failed_requests) /
             static_cast<double>(sum_out.total_requests))
          : 0.0;
  sum_out.requests_per_sec =
      static_cast<double>(sum_out.total_requests) / elapsed_sec;

  if (!all_latencies_us.empty()) {
    std::sort(all_latencies_us.begin(), all_latencies_us.end());
    auto pick_q = [&](double q) -> int64_t {
      const double pos = q * static_cast<double>(all_latencies_us.size() - 1U);
      const size_t idx =
          std::min(all_latencies_us.size() - 1U, static_cast<size_t>(pos + 0.5));
      return all_latencies_us[idx];
    };
    const int64_t p50_us = std::max<int64_t>(1, pick_q(0.50));
    const int64_t p90_us = std::max<int64_t>(p50_us, pick_q(0.90));
    const int64_t p95_us = std::max<int64_t>(p90_us, pick_q(0.95));
    const int64_t p99_us = std::max<int64_t>(p95_us, pick_q(0.99));
    const int64_t max_us =
        std::max<int64_t>(p99_us, all_latencies_us.back());

    sum_out.p50_ms = static_cast<double>(p50_us) / 1000.0;
    sum_out.p90_ms = static_cast<double>(p90_us) / 1000.0;
    sum_out.p95_ms = static_cast<double>(p95_us) / 1000.0;
    sum_out.p99_ms = static_cast<double>(p99_us) / 1000.0;
    sum_out.max_ms = static_cast<double>(max_us) / 1000.0;

    if (opts.auto_step_hunter) {
      const int64_t knee_rc =
          Aegis::Quant::testudo_jmx_eval_saturation_knee_gate(
              sum_out.total_requests, sum_out.failed_requests, p50_us, p99_us);
      if (knee_rc == 2) {
        sum_out.knee_detected = true;
        sum_out.knee_vus = (opts.override_vus > 0)
                               ? opts.override_vus
                               : (plan.thread_groups.empty()
                                      ? 1
                                      : plan.thread_groups[0].num_threads);
      }
    }
  }

  if (opts.generate_report && !opts.report_dir.empty()) {
    std::cout << "[REPORT] Generating HTML Dashboard in: "
              << opts.report_dir.string() << "\n";
    if (write_static_html_dashboard(opts.report_dir, plan.name, sum_out)) {
      std::cout << "[REPORT] HTML Dashboard ready at "
                << (opts.report_dir / "index.html").string() << "\n";
    }
  }
  return true;
}

}  // namespace testudo::jmx
