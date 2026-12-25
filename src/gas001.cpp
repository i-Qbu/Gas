// GAS-001: application-state save and reconstruction.
// This is not OS process live migration and not LLM state transfer.

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>

#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

namespace {

constexpr uint64_t kFnvOffset = 14695981039346656037ULL;
constexpr uint64_t kFnvPrime = 1099511628211ULL;

struct State {
  uint64_t steps = 0;
  int64_t acc = 0;
  uint64_t mix = kFnvOffset;
  std::vector<int32_t> trace;
};

struct InputFile {
  std::string id;
  std::vector<int32_t> items;
};

struct Checkpoint {
  std::string input_id;
  uint64_t input_hash = 0;
  State state;
};

uint64_t fnv1a64(const void* data, size_t n, uint64_t h = kFnvOffset) {
  const unsigned char* p = static_cast<const unsigned char*>(data);
  for (size_t i = 0; i < n; ++i) {
    h ^= static_cast<uint64_t>(p[i]);
    h *= kFnvPrime;
  }
  return h;
}

uint64_t fnv1a64_str(const std::string& s, uint64_t h = kFnvOffset) {
  return fnv1a64(s.data(), s.size(), h);
}

std::string hex64(uint64_t v) {
  char buf[17];
  snprintf(buf, sizeof(buf), "%016llx", static_cast<unsigned long long>(v));
  return std::string(buf);
}

bool parse_hex64(const std::string& s, uint64_t* out) {
  if (s.size() != 16) return false;
  uint64_t v = 0;
  for (char c : s) {
    v <<= 4;
    if (c >= '0' && c <= '9') v |= static_cast<uint64_t>(c - '0');
    else if (c >= 'a' && c <= 'f') v |= static_cast<uint64_t>(c - 'a' + 10);
    else if (c >= 'A' && c <= 'F') v |= static_cast<uint64_t>(c - 'A' + 10);
    else return false;
  }
  *out = v;
  return true;
}

uint64_t monotonic_ns() {
  timespec ts;
  if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) {
    perror("clock_gettime");
    exit(1);
  }
  return static_cast<uint64_t>(ts.tv_sec) * 1000000000ULL +
         static_cast<uint64_t>(ts.tv_nsec);
}

void apply_item(State* st, int32_t x) {
  st->steps += 1;
  st->acc += static_cast<int64_t>(x);
  st->mix ^= static_cast<uint64_t>(static_cast<uint32_t>(x));
  st->mix *= kFnvPrime;
  st->mix ^= st->steps;
  st->trace.push_back(x);
}

std::string read_file(const std::string& path, bool* ok) {
  std::ifstream in(path, std::ios::binary);
  if (!in) {
    *ok = false;
    return {};
  }
  std::ostringstream ss;
  ss << in.rdbuf();
  *ok = true;
  return ss.str();
}

bool write_file(const std::string& path, const std::string& data) {
  std::string tmp = path + ".tmp";
  {
    std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
    if (!out) return false;
    out << data;
    if (!out) return false;
  }
  if (rename(tmp.c_str(), path.c_str()) != 0) {
    unlink(tmp.c_str());
    return false;
  }
  return true;
}

bool parse_int32(const std::string& s, int32_t* out) {
  if (s.empty()) return false;
  char* end = nullptr;
  errno = 0;
  long v = strtol(s.c_str(), &end, 10);
  if (errno != 0 || end == s.c_str() || *end != '\0') return false;
  if (v < INT32_MIN || v > INT32_MAX) return false;
  *out = static_cast<int32_t>(v);
  return true;
}

bool parse_int64(const std::string& s, int64_t* out) {
  if (s.empty()) return false;
  char* end = nullptr;
  errno = 0;
  long long v = strtoll(s.c_str(), &end, 10);
  if (errno != 0 || end == s.c_str() || *end != '\0') return false;
  *out = static_cast<int64_t>(v);
  return true;
}

bool parse_uint64(const std::string& s, uint64_t* out) {
  if (s.empty() || s[0] == '-') return false;
  char* end = nullptr;
  errno = 0;
  unsigned long long v = strtoull(s.c_str(), &end, 10);
  if (errno != 0 || end == s.c_str() || *end != '\0') return false;
  *out = static_cast<uint64_t>(v);
  return true;
}

std::vector<std::string> split_lines(const std::string& text) {
  std::vector<std::string> lines;
  std::string cur;
  for (char c : text) {
    if (c == '\n') {
      if (!cur.empty() && cur.back() == '\r') cur.pop_back();
      lines.push_back(cur);
      cur.clear();
    } else {
      cur.push_back(c);
    }
  }
  if (!cur.empty()) {
    if (cur.back() == '\r') cur.pop_back();
    lines.push_back(cur);
  }
  return lines;
}

bool parse_input(const std::string& text, const char* magic, InputFile* out,
                 std::string* err) {
  auto lines = split_lines(text);
  if (lines.empty() || lines[0] != std::string(magic) + " 1") {
    *err = "bad_magic";
    return false;
  }
  bool saw_id = false;
  for (size_t i = 1; i < lines.size(); ++i) {
    const std::string& line = lines[i];
    if (line.empty()) continue;
    if (line.rfind("id ", 0) == 0) {
      if (saw_id) {
        *err = "duplicate_id";
        return false;
      }
      out->id = line.substr(3);
      if (out->id.empty()) {
        *err = "empty_id";
        return false;
      }
      saw_id = true;
    } else if (line.rfind("item ", 0) == 0) {
      int32_t v = 0;
      if (!parse_int32(line.substr(5), &v)) {
        *err = "bad_item";
        return false;
      }
      out->items.push_back(v);
    } else {
      *err = "bad_line";
      return false;
    }
  }
  if (!saw_id) {
    *err = "missing_id";
    return false;
  }
  return true;
}

std::string canonical_input(const InputFile& in) {
  std::ostringstream ss;
  ss << "id " << in.id << "\n";
  for (int32_t x : in.items) ss << "item " << x << "\n";
  return ss.str();
}

uint64_t input_hash(const InputFile& in) {
  return fnv1a64_str(canonical_input(in));
}

std::string format_trace(const std::vector<int32_t>& trace) {
  std::ostringstream ss;
  for (size_t i = 0; i < trace.size(); ++i) {
    if (i) ss << ' ';
    ss << trace[i];
  }
  return ss.str();
}

std::string checkpoint_body(const Checkpoint& ck) {
  std::ostringstream ss;
  ss << "GAS001-CKPT 1\n";
  ss << "input_id " << ck.input_id << "\n";
  ss << "input_hash " << hex64(ck.input_hash) << "\n";
  ss << "point after_prefix\n";
  ss << "steps " << ck.state.steps << "\n";
  ss << "acc " << ck.state.acc << "\n";
  ss << "mix " << hex64(ck.state.mix) << "\n";
  ss << "trace_len " << ck.state.trace.size() << "\n";
  ss << "trace " << format_trace(ck.state.trace) << "\n";
  return ss.str();
}

std::string checkpoint_text(const Checkpoint& ck) {
  std::string body = checkpoint_body(ck);
  uint64_t sum = fnv1a64_str(body);
  return body + "checksum " + hex64(sum) + "\n";
}

bool parse_checkpoint(const std::string& text, Checkpoint* out, std::string* err) {
  auto lines = split_lines(text);
  if (lines.size() < 10) {
    *err = "truncated";
    return false;
  }
  if (lines[0] != "GAS001-CKPT 1") {
    *err = "bad_magic";
    return false;
  }
  if (lines.back().rfind("checksum ", 0) != 0) {
    *err = "missing_checksum";
    return false;
  }
  uint64_t recorded = 0;
  if (!parse_hex64(lines.back().substr(9), &recorded)) {
    *err = "bad_checksum_field";
    return false;
  }

  // Reconstruct the exact body bytes that were hashed: every line except the
  // checksum line, each followed by '\n'.
  std::string body;
  for (size_t i = 0; i + 1 < lines.size(); ++i) {
    body += lines[i];
    body += '\n';
  }
  uint64_t actual = fnv1a64_str(body);
  if (actual != recorded) {
    *err = "checksum_mismatch";
    return false;
  }

  auto need = [&](size_t idx, const char* key, std::string* value) -> bool {
    std::string prefix = std::string(key) + " ";
    if (idx >= lines.size() || lines[idx].rfind(prefix, 0) != 0) {
      *err = std::string("missing_") + key;
      return false;
    }
    *value = lines[idx].substr(prefix.size());
    return true;
  };

  std::string input_id, input_hash_s, point, steps_s, acc_s, mix_s, trace_len_s,
      trace_s;
  if (!need(1, "input_id", &input_id)) return false;
  if (!need(2, "input_hash", &input_hash_s)) return false;
  if (!need(3, "point", &point)) return false;
  if (!need(4, "steps", &steps_s)) return false;
  if (!need(5, "acc", &acc_s)) return false;
  if (!need(6, "mix", &mix_s)) return false;
  if (!need(7, "trace_len", &trace_len_s)) return false;
  if (lines.size() < 9 || lines[8].rfind("trace", 0) != 0) {
    *err = "missing_trace";
    return false;
  }
  if (lines[8] == "trace") trace_s = "";
  else if (lines[8].rfind("trace ", 0) == 0) trace_s = lines[8].substr(6);
  else {
    *err = "missing_trace";
    return false;
  }
  if (lines.size() != 10) {
    *err = "extra_lines";
    return false;
  }
  if (point != "after_prefix") {
    *err = "bad_point";
    return false;
  }

  uint64_t input_hash_v = 0, steps = 0, mix = 0, trace_len = 0;
  int64_t acc = 0;
  if (!parse_hex64(input_hash_s, &input_hash_v) || !parse_uint64(steps_s, &steps) ||
      !parse_int64(acc_s, &acc) || !parse_hex64(mix_s, &mix) ||
      !parse_uint64(trace_len_s, &trace_len)) {
    *err = "bad_field";
    return false;
  }

  std::vector<int32_t> trace;
  if (!trace_s.empty()) {
    std::istringstream ts(trace_s);
    std::string tok;
    while (ts >> tok) {
      int32_t v = 0;
      if (!parse_int32(tok, &v)) {
        *err = "bad_trace";
        return false;
      }
      trace.push_back(v);
    }
  }
  if (trace.size() != trace_len || steps != trace_len) {
    *err = "trace_len_mismatch";
    return false;
  }

  out->input_id = input_id;
  out->input_hash = input_hash_v;
  out->state.steps = steps;
  out->state.acc = acc;
  out->state.mix = mix;
  out->state.trace = trace;
  return true;
}

std::string result_text(const State& st, uint64_t elapsed_ns) {
  std::ostringstream ss;
  ss << "GAS001-RESULT 1\n";
  ss << "status ok\n";
  ss << "steps " << st.steps << "\n";
  ss << "acc " << st.acc << "\n";
  ss << "mix " << hex64(st.mix) << "\n";
  ss << "trace_len " << st.trace.size() << "\n";
  ss << "trace " << format_trace(st.trace) << "\n";
  ss << "elapsed_ns " << elapsed_ns << "\n";
  ss << "pid " << static_cast<long>(getpid()) << "\n";
  return ss.str();
}

void write_metrics(const std::string& path, uint64_t elapsed_ns) {
  if (path.empty()) return;
  std::ostringstream ss;
  ss << "elapsed_ns " << elapsed_ns << "\n";
  ss << "pid " << static_cast<long>(getpid()) << "\n";
  if (!write_file(path, ss.str())) {
    std::cerr << "REJECT reason=metrics_write_failed\n";
    exit(1);
  }
}

const char* arg_value(int argc, char** argv, const char* key) {
  for (int i = 1; i + 1 < argc; ++i) {
    if (strcmp(argv[i], key) == 0) return argv[i + 1];
  }
  return nullptr;
}

bool load_input_path(const char* path, const char* magic, InputFile* out) {
  bool ok = false;
  std::string text = read_file(path, &ok);
  if (!ok) {
    std::cerr << "REJECT reason=cannot_read_input path=" << path << "\n";
    return false;
  }
  std::string err;
  if (!parse_input(text, magic, out, &err)) {
    std::cerr << "REJECT reason=" << err << " path=" << path << "\n";
    return false;
  }
  return true;
}

int cmd_control(int argc, char** argv) {
  const char* prefix_path = arg_value(argc, argv, "--prefix");
  const char* cont_path = arg_value(argc, argv, "--cont");
  const char* out_path = arg_value(argc, argv, "--out");
  const char* metrics_path = arg_value(argc, argv, "--metrics");
  if (!prefix_path || !cont_path || !out_path) {
    std::cerr << "usage: control --prefix P --cont C --out O [--metrics M]\n";
    return 1;
  }
  uint64_t t0 = monotonic_ns();
  InputFile prefix, cont;
  if (!load_input_path(prefix_path, "GAS001-INPUT", &prefix)) return 2;
  if (!load_input_path(cont_path, "GAS001-CONT", &cont)) return 2;
  State st;
  for (int32_t x : prefix.items) apply_item(&st, x);
  for (int32_t x : cont.items) apply_item(&st, x);
  uint64_t elapsed = monotonic_ns() - t0;
  if (!write_file(out_path, result_text(st, elapsed))) {
    std::cerr << "REJECT reason=result_write_failed\n";
    return 1;
  }
  write_metrics(metrics_path ? metrics_path : "", elapsed);
  std::cout << "OK control steps=" << st.steps << " acc=" << st.acc
            << " mix=" << hex64(st.mix) << " pid=" << getpid()
            << " elapsed_ns=" << elapsed << "\n";
  return 0;
}

int cmd_checkpoint(int argc, char** argv) {
  const char* prefix_path = arg_value(argc, argv, "--prefix");
  const char* out_path = arg_value(argc, argv, "--out");
  const char* metrics_path = arg_value(argc, argv, "--metrics");
  if (!prefix_path || !out_path) {
    std::cerr << "usage: checkpoint --prefix P --out CKPT [--metrics M]\n";
    return 1;
  }
  uint64_t t0 = monotonic_ns();
  InputFile prefix;
  if (!load_input_path(prefix_path, "GAS001-INPUT", &prefix)) return 2;
  State st;
  for (int32_t x : prefix.items) apply_item(&st, x);
  Checkpoint ck;
  ck.input_id = prefix.id;
  ck.input_hash = input_hash(prefix);
  ck.state = st;
  uint64_t elapsed = monotonic_ns() - t0;
  if (!write_file(out_path, checkpoint_text(ck))) {
    std::cerr << "REJECT reason=checkpoint_write_failed\n";
    return 1;
  }
  write_metrics(metrics_path ? metrics_path : "", elapsed);
  std::cout << "OK checkpoint point=after_prefix steps=" << st.steps
            << " acc=" << st.acc << " mix=" << hex64(st.mix)
            << " input_id=" << ck.input_id
            << " input_hash=" << hex64(ck.input_hash) << " pid=" << getpid()
            << " elapsed_ns=" << elapsed << "\n";
  return 0;
}

int cmd_resume(int argc, char** argv) {
  const char* ckpt_path = arg_value(argc, argv, "--checkpoint");
  const char* prefix_path = arg_value(argc, argv, "--prefix");
  const char* cont_path = arg_value(argc, argv, "--cont");
  const char* out_path = arg_value(argc, argv, "--out");
  const char* metrics_path = arg_value(argc, argv, "--metrics");
  if (!ckpt_path || !prefix_path || !cont_path || !out_path) {
    std::cerr << "usage: resume --checkpoint K --prefix P --cont C --out O [--metrics M]\n";
    return 1;
  }

  uint64_t t0 = monotonic_ns();
  bool ok = false;
  std::string ck_text = read_file(ckpt_path, &ok);
  if (!ok) {
    std::cerr << "REJECT reason=cannot_read_checkpoint\n";
    return 3;
  }
  Checkpoint ck;
  std::string err;
  if (!parse_checkpoint(ck_text, &ck, &err)) {
    std::cerr << "REJECT reason=" << err << "\n";
    return 3;
  }

  InputFile prefix, cont;
  if (!load_input_path(prefix_path, "GAS001-INPUT", &prefix)) return 2;
  if (!load_input_path(cont_path, "GAS001-CONT", &cont)) return 2;

  uint64_t resume_hash = input_hash(prefix);
  if (prefix.id != ck.input_id || resume_hash != ck.input_hash) {
    std::cerr << "REJECT reason=input_mismatch"
              << " checkpoint_id=" << ck.input_id
              << " resume_id=" << prefix.id
              << " checkpoint_hash=" << hex64(ck.input_hash)
              << " resume_hash=" << hex64(resume_hash) << "\n";
    return 4;
  }

  State st = ck.state;
  for (int32_t x : cont.items) apply_item(&st, x);
  uint64_t elapsed = monotonic_ns() - t0;
  if (!write_file(out_path, result_text(st, elapsed))) {
    std::cerr << "REJECT reason=result_write_failed\n";
    return 1;
  }
  write_metrics(metrics_path ? metrics_path : "", elapsed);
  std::cout << "OK resume steps=" << st.steps << " acc=" << st.acc
            << " mix=" << hex64(st.mix) << " pid=" << getpid()
            << " elapsed_ns=" << elapsed << "\n";
  return 0;
}

// ---- local operator endpoints (Unix domain socket; not a network service) ----

volatile sig_atomic_t g_stop = 0;

void on_signal(int) { g_stop = 1; }

bool sock_write_line(int fd, const std::string& line) {
  std::string data = line + "\n";
  size_t off = 0;
  while (off < data.size()) {
    ssize_t n = write(fd, data.data() + off, data.size() - off);
    if (n < 0) {
      if (errno == EINTR) continue;
      return false;
    }
    off += static_cast<size_t>(n);
  }
  return true;
}

bool sock_read_line(int fd, std::string* out) {
  out->clear();
  char c;
  while (true) {
    ssize_t n = read(fd, &c, 1);
    if (n < 0) {
      if (errno == EINTR) continue;
      return false;
    }
    if (n == 0) return !out->empty();
    if (c == '\n') return true;
    if (c != '\r') out->push_back(c);
    if (out->size() > 4096) return false;
  }
}

int connect_sock(const char* path) {
  int fd = socket(AF_UNIX, SOCK_STREAM, 0);
  if (fd < 0) return -1;
  sockaddr_un addr;
  memset(&addr, 0, sizeof(addr));
  addr.sun_family = AF_UNIX;
  if (strlen(path) >= sizeof(addr.sun_path)) {
    close(fd);
    return -1;
  }
  strncpy(addr.sun_path, path, sizeof(addr.sun_path) - 1);
  if (connect(fd, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
    close(fd);
    return -1;
  }
  return fd;
}

std::string status_line(const State& st, uint64_t last_seq) {
  std::ostringstream ss;
  ss << "OK steps=" << st.steps << " acc=" << st.acc << " mix=" << hex64(st.mix)
     << " last_seq=" << last_seq << " pid=" << getpid();
  return ss.str();
}

int cmd_task(int argc, char** argv) {
  const char* sock_path = arg_value(argc, argv, "--sock");
  const char* log_path = arg_value(argc, argv, "--log");
  const char* ready_path = arg_value(argc, argv, "--ready");
  if (!sock_path || !log_path) {
    std::cerr << "usage: task --sock S --log L [--ready R]\n";
    return 1;
  }

  signal(SIGINT, on_signal);
  signal(SIGTERM, on_signal);
  signal(SIGPIPE, SIG_IGN);

  unlink(sock_path);
  int srv = socket(AF_UNIX, SOCK_STREAM, 0);
  if (srv < 0) {
    perror("socket");
    return 1;
  }
  sockaddr_un addr;
  memset(&addr, 0, sizeof(addr));
  addr.sun_family = AF_UNIX;
  if (strlen(sock_path) >= sizeof(addr.sun_path)) {
    std::cerr << "REJECT reason=sock_path_too_long\n";
    return 1;
  }
  strncpy(addr.sun_path, sock_path, sizeof(addr.sun_path) - 1);
  if (bind(srv, reinterpret_cast<sockaddr*>(&addr), sizeof(addr)) != 0) {
    perror("bind");
    return 1;
  }
  if (listen(srv, 16) != 0) {
    perror("listen");
    return 1;
  }

  std::ofstream log(log_path, std::ios::app);
  if (!log) {
    std::cerr << "REJECT reason=cannot_open_log\n";
    return 1;
  }
  log << "START pid=" << getpid() << "\n";
  log.flush();

  if (ready_path) {
    std::ofstream ready(ready_path);
    ready << getpid() << "\n";
  }

  State st;
  uint64_t last_seq = 0;
  std::vector<int32_t> applied_value;  // index = seq
  std::vector<char> applied_flag;      // index = seq

  while (!g_stop) {
    fd_set rfds;
    FD_ZERO(&rfds);
    FD_SET(srv, &rfds);
    timeval tv;
    tv.tv_sec = 0;
    tv.tv_usec = 200000;
    int sel = select(srv + 1, &rfds, nullptr, nullptr, &tv);
    if (sel < 0) {
      if (errno == EINTR) continue;
      perror("select");
      break;
    }
    if (sel == 0) continue;

    int cfd = accept(srv, nullptr, nullptr);
    if (cfd < 0) {
      if (errno == EINTR) continue;
      perror("accept");
      break;
    }

    std::string req;
    if (!sock_read_line(cfd, &req)) {
      close(cfd);
      continue;
    }

    if (req == "STATUS") {
      sock_write_line(cfd, status_line(st, last_seq));
    } else if (req == "SHUTDOWN") {
      sock_write_line(cfd, "OK shutdown");
      log << "SHUTDOWN\n";
      log.flush();
      close(cfd);
      break;
    } else if (req.rfind("APPLY ", 0) == 0) {
      std::istringstream iss(req.substr(6));
      std::string seq_s, val_s;
      if (!(iss >> seq_s >> val_s)) {
        sock_write_line(cfd, "REJECT reason=bad_apply");
        close(cfd);
        continue;
      }
      uint64_t seq = 0;
      int32_t value = 0;
      if (!parse_uint64(seq_s, &seq) || seq == 0 || !parse_int32(val_s, &value)) {
        sock_write_line(cfd, "REJECT reason=bad_apply");
        close(cfd);
        continue;
      }
      if (seq <= last_seq) {
        if (seq < applied_flag.size() && applied_flag[seq] && applied_value[seq] == value) {
          std::ostringstream resp;
          resp << "ALREADY seq=" << seq << " steps=" << st.steps
               << " last_seq=" << last_seq;
          sock_write_line(cfd, resp.str());
          log << "ALREADY seq=" << seq << " value=" << value
              << " steps=" << st.steps << "\n";
          log.flush();
        } else {
          sock_write_line(cfd, "REJECT reason=seq_conflict");
          log << "REJECT seq_conflict seq=" << seq << "\n";
          log.flush();
        }
      } else if (seq != last_seq + 1) {
        sock_write_line(cfd, "REJECT reason=seq_gap");
        log << "REJECT seq_gap seq=" << seq << " last_seq=" << last_seq << "\n";
        log.flush();
      } else {
        apply_item(&st, value);
        last_seq = seq;
        if (applied_value.size() <= seq) {
          applied_value.resize(seq + 1, 0);
          applied_flag.resize(seq + 1, 0);
        }
        applied_value[seq] = value;
        applied_flag[seq] = 1;
        std::ostringstream resp;
        resp << "APPLIED seq=" << seq << " steps=" << st.steps
             << " acc=" << st.acc << " mix=" << hex64(st.mix)
             << " last_seq=" << last_seq;
        sock_write_line(cfd, resp.str());
        log << "APPLIED seq=" << seq << " value=" << value
            << " steps=" << st.steps << " acc=" << st.acc
            << " mix=" << hex64(st.mix) << "\n";
        log.flush();
      }
    } else {
      sock_write_line(cfd, "REJECT reason=unknown_command");
    }
    close(cfd);
  }

  close(srv);
  unlink(sock_path);
  log << "STOP steps=" << st.steps << " last_seq=" << last_seq << "\n";
  return 0;
}

int request_once(const char* sock_path, const std::string& req, std::string* resp) {
  int fd = -1;
  for (int i = 0; i < 50; ++i) {
    fd = connect_sock(sock_path);
    if (fd >= 0) break;
    usleep(20000);
  }
  if (fd < 0) {
    std::cerr << "REJECT reason=connect_failed\n";
    return 1;
  }
  if (!sock_write_line(fd, req) || !sock_read_line(fd, resp)) {
    close(fd);
    std::cerr << "REJECT reason=rpc_failed\n";
    return 1;
  }
  close(fd);
  return 0;
}

int cmd_observe(int argc, char** argv) {
  const char* sock_path = arg_value(argc, argv, "--sock");
  if (!sock_path) {
    std::cerr << "usage: observe --sock S\n";
    return 1;
  }
  std::string resp;
  int rc = request_once(sock_path, "STATUS", &resp);
  if (rc != 0) return rc;
  std::cout << resp << " pid_observer=" << getpid() << "\n";
  return resp.rfind("OK ", 0) == 0 ? 0 : 2;
}

int cmd_command(int argc, char** argv) {
  const char* sock_path = arg_value(argc, argv, "--sock");
  const char* seq_s = arg_value(argc, argv, "--seq");
  const char* value_s = arg_value(argc, argv, "--value");
  if (!sock_path || !seq_s || !value_s) {
    std::cerr << "usage: command --sock S --seq N --value V\n";
    return 1;
  }
  std::string resp;
  std::string req = std::string("APPLY ") + seq_s + " " + value_s;
  int rc = request_once(sock_path, req, &resp);
  if (rc != 0) return rc;
  std::cout << resp << " pid_operator=" << getpid() << "\n";
  if (resp.rfind("APPLIED ", 0) == 0 || resp.rfind("ALREADY ", 0) == 0) return 0;
  return 2;
}

int cmd_shutdown(int argc, char** argv) {
  const char* sock_path = arg_value(argc, argv, "--sock");
  if (!sock_path) {
    std::cerr << "usage: shutdown --sock S\n";
    return 1;
  }
  std::string resp;
  int rc = request_once(sock_path, "SHUTDOWN", &resp);
  if (rc != 0) return rc;
  std::cout << resp << "\n";
  return 0;
}

void usage() {
  std::cerr
      << "gas001 control|checkpoint|resume|task|observe|command|shutdown ...\n";
}

}  // namespace

int main(int argc, char** argv) {
  if (argc < 2) {
    usage();
    return 1;
  }
  std::string cmd = argv[1];
  if (cmd == "control") return cmd_control(argc, argv);
  if (cmd == "checkpoint") return cmd_checkpoint(argc, argv);
  if (cmd == "resume") return cmd_resume(argc, argv);
  if (cmd == "task") return cmd_task(argc, argv);
  if (cmd == "observe") return cmd_observe(argc, argv);
  if (cmd == "command") return cmd_command(argc, argv);
  if (cmd == "shutdown") return cmd_shutdown(argc, argv);
  usage();
  return 1;
}
