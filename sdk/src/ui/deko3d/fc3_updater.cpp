// Far Cry 3 (Switch) GitHub release checker & safe self-updater.
// Uses native libnx services (nifm, ssl, sha256, pad, envSetNextLoad) + zlib (already linked).
// Never modifies fc3.toml or user saves.

#include <rex/ui/fc3_updater.h>

#include <rex/cvar.h>
#include <rex/logging.h>
#include <rex/ui/presenter.h>
#if defined(FC3_GAME_BD)
#include <rex/ui/bd_menu_switch.h>
#include <rex/ui/cambio_archivos.h>
#endif

#include <algorithm>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#if defined(__SWITCH__)
#include <arpa/inet.h>
#include <errno.h>
#include <fcntl.h>
#include <netdb.h>
#include <poll.h>
#include <sys/socket.h>
#include <sys/time.h>
#include <unistd.h>
#include <zlib.h>

#include <switch.h>
#endif

// Without a repository (kGithubRepo below, empty until Blood Dragon has a release) nothing is asked: naming it is all it
// takes for the notice of a new version.
constexpr bool kCheckUpdatesDefault = true;
REXCVAR_DEFINE_BOOL(fc3_check_updates, kCheckUpdatesDefault, "FC3",
                    "Check GitHub releases in the background on startup")
    .lifecycle(rex::cvar::Lifecycle::kInitOnly);

namespace rex::ui {

namespace {

// What this build updates itself from and which files it replaces. A build must never install another game's files.
#if defined(FC3_GAME_BD)
#define FC3_UPD_REPO "F-CryBD-NX"  // answers 404 (shown as a failed check) until the repository is public and has a release
#define FC3_UPD_DIR "fcbd-nx"
#define FC3_UPD_NRO "fcbd.nro"
#define FC3_UPD_LIB "fcbddk_shaders.dslib"
#define FC3_UPD_CACHE "shadercache_dksh.bin"  // made from that library: both follow the NRO
#elif defined(FC3_GAME_FC4)
#define FC3_UPD_REPO ""
#define FC3_UPD_DIR "fc4-nx"
#define FC3_UPD_NRO "fc4.nro"
#define FC3_UPD_LIB "fc4dk_shaders.dslib"
#else
#define FC3_UPD_REPO "F-Cry3-NX"
#define FC3_UPD_DIR "fc3-nx"
#define FC3_UPD_NRO "fc3.nro"
#define FC3_UPD_LIB "fc3dk_shaders.dslib"
#endif
constexpr const char* kGithubOwner = "plv890";
constexpr const char* kGithubRepo = FC3_UPD_REPO;
constexpr const char* kNroPath = "/switch/" FC3_UPD_DIR "/" FC3_UPD_NRO;
constexpr const char* kShadersPath = "/switch/" FC3_UPD_DIR "/" FC3_UPD_LIB;
constexpr const char* kBaseDir = "/switch/" FC3_UPD_DIR;

struct ParsedVersion {
  int major = 0;
  int minor = 0;
  int patch = 0;
  std::string suffix;
};

ParsedVersion ParseVersion(const std::string& raw) {
  ParsedVersion v;
  size_t i = 0;
  while (i < raw.size() && std::isspace(static_cast<unsigned char>(raw[i]))) ++i;
  if (i < raw.size() && (raw[i] == 'v' || raw[i] == 'V')) ++i;

  auto read_num = [&]() -> int {
    int val = 0;
    while (i < raw.size() && std::isdigit(static_cast<unsigned char>(raw[i]))) {
      val = val * 10 + (raw[i] - '0');
      ++i;
    }
    return val;
  };

  v.major = read_num();
  if (i < raw.size() && raw[i] == '.') {
    ++i;
    v.minor = read_num();
  }
  if (i < raw.size() && raw[i] == '.') {
    ++i;
    v.patch = read_num();
  }
  while (i < raw.size() && std::isalnum(static_cast<unsigned char>(raw[i]))) {
    v.suffix.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(raw[i]))));
    ++i;
  }
  return v;
}

std::string StripLeadingV(const std::string& s) {
  if (!s.empty() && (s[0] == 'v' || s[0] == 'V')) return s.substr(1);
  return s;
}

struct EstadoUpdater {
  std::mutex mtx;
  ModoPantallaCarga modo = ModoPantallaCarga::kInicio;
  EstadoActualizacion estado = EstadoActualizacion::kInactivo;
  std::string version_nueva;
  std::string asset_name;
  std::string asset_url;
  std::string asset_sha256;
  uint64_t asset_size = 0;
  uint64_t descargado = 0;
  float progreso = 0.0f;
  float anim_fase = 0.0f;
  bool y_presionado = false;
  std::string error_texto;
  std::atomic<bool> dirty{false};
  std::atomic<bool> check_started{false};
  std::atomic<bool> check_done{false};
  std::atomic<bool> install_started{false};
  std::thread check_thread;
  std::thread install_thread;
};

EstadoUpdater& G() {
  static EstadoUpdater s;
  return s;
}

void MarcarDirty() { G().dirty.store(true, std::memory_order_release); }

#if defined(__SWITCH__)

void AsegurarSockets() {
  static std::once_flag once;
  std::call_once(once, []() {
    Result rc = socketInitializeDefault();
    if (R_FAILED(rc)) {
      REXLOG_WARN("[updater] socketInitializeDefault failed: 0x{:X}", rc);
    }
  });
}

bool TieneInternet() {
  if (R_FAILED(nifmInitialize(NifmServiceType_User))) return false;
  NifmInternetConnectionType type = NifmInternetConnectionType_WiFi;
  u32 strength = 0;
  NifmInternetConnectionStatus status = NifmInternetConnectionStatus_ConnectingUnknown1;
  Result rc = nifmGetInternetConnectionStatus(&type, &strength, &status);
  nifmExit();
  return R_SUCCEEDED(rc) && status == NifmInternetConnectionStatus_Connected;
}

struct ParsedUrl {
  std::string host;
  std::string port = "443";
  std::string path = "/";
  bool https = true;
};

bool ParseUrl(const std::string& url, ParsedUrl& out) {
  size_t pos = 0;
  if (url.rfind("https://", 0) == 0) {
    out.https = true;
    out.port = "443";
    pos = 8;
  } else if (url.rfind("http://", 0) == 0) {
    out.https = false;
    out.port = "80";
    pos = 7;
  } else {
    return false;
  }
  size_t slash = url.find('/', pos);
  std::string hostport = (slash == std::string::npos) ? url.substr(pos) : url.substr(pos, slash - pos);
  out.path = (slash == std::string::npos) ? "/" : url.substr(slash);
  size_t colon = hostport.find(':');
  if (colon != std::string::npos) {
    out.host = hostport.substr(0, colon);
    out.port = hostport.substr(colon + 1);
  } else {
    out.host = hostport;
  }
  return !out.host.empty();
}

int ConnectWithTimeout(const std::string& host, const std::string& port, int timeout_ms) {
  addrinfo hints{};
  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_STREAM;
  addrinfo* res = nullptr;
  if (getaddrinfo(host.c_str(), port.c_str(), &hints, &res) != 0 || !res) {
    return -1;
  }
  int fd = -1;
  for (addrinfo* p = res; p; p = p->ai_next) {
    fd = socket(p->ai_family, p->ai_socktype, p->ai_protocol);
    if (fd < 0) continue;

    int flags = fcntl(fd, F_GETFL, 0);
    if (flags >= 0) fcntl(fd, F_SETFL, flags | O_NONBLOCK);

    int rc = connect(fd, p->ai_addr, p->ai_addrlen);
    if (rc < 0 && errno != EINPROGRESS) {
      close(fd);
      fd = -1;
      continue;
    }
    if (rc < 0) {
      pollfd pfd{};
      pfd.fd = fd;
      pfd.events = POLLOUT;
      int prc = poll(&pfd, 1, timeout_ms);
      int so_err = 0;
      socklen_t slen = sizeof(so_err);
      if (prc <= 0 || getsockopt(fd, SOL_SOCKET, SO_ERROR, &so_err, &slen) < 0 || so_err != 0) {
        close(fd);
        fd = -1;
        continue;
      }
    }
    if (flags >= 0) fcntl(fd, F_SETFL, flags);
    break;
  }
  freeaddrinfo(res);
  return fd;
}

struct HttpResponse {
  int status = 0;
  std::string location;
  std::string body;
  uint64_t content_length = 0;
  bool chunked = false;
  std::string error;
};

using BodySink = bool (*)(const uint8_t* data, size_t len, void* user);

bool HttpsGet(const std::string& start_url, const char* accept_hdr,
              int connect_timeout_ms, int io_timeout_ms,
              HttpResponse& resp, BodySink sink, void* sink_user,
              int max_redirects = 6) {
  std::string current_url = start_url;

  for (int hop = 0; hop <= max_redirects; ++hop) {
    ParsedUrl u;
    if (!ParseUrl(current_url, u) || !u.https) {
      resp.error = "bad URL";
      return false;
    }

    int fd = ConnectWithTimeout(u.host, u.port, connect_timeout_ms);
    if (fd < 0) {
      resp.error = "connect failed";
      return false;
    }

    timeval tv{};
    tv.tv_sec = io_timeout_ms / 1000;
    tv.tv_usec = (io_timeout_ms % 1000) * 1000;
    setsockopt(fd, SOL_SOCKET, SO_RCVTIMEO, &tv, sizeof(tv));
    setsockopt(fd, SOL_SOCKET, SO_SNDTIMEO, &tv, sizeof(tv));

    Result rc = sslInitialize(2);
    if (R_FAILED(rc)) {
      close(fd);
      resp.error = "ssl init failed";
      return false;
    }

    SslContext ctx{};
    SslConnection conn{};
    bool ctx_open = false;
    bool conn_open = false;
    auto cleanup = [&]() {
      if (conn_open) sslConnectionClose(&conn);
      if (ctx_open) sslContextClose(&ctx);
      sslExit();
      close(fd);
    };

    rc = sslCreateContext(&ctx, SslVersion_TlsV12 | SslVersion_TlsV13);
    if (R_FAILED(rc)) {
      rc = sslCreateContext(&ctx, SslVersion_Auto);
    }
    if (R_FAILED(rc)) {
      cleanup();
      resp.error = "ssl ctx failed";
      return false;
    }
    ctx_open = true;

    rc = sslContextCreateConnection(&ctx, &conn);
    if (R_FAILED(rc)) {
      cleanup();
      resp.error = "ssl conn failed";
      return false;
    }
    conn_open = true;

    sslConnectionSetOption(&conn, SslOptionType_DoNotCloseSocket, true);
    errno = 0;
    int out_fd = socketSslConnectionSetSocketDescriptor(&conn, fd);
    if (out_fd < 0 && errno != ENOENT) {
      cleanup();
      resp.error = "ssl sock failed";
      return false;
    }
    if (out_fd >= 0 && out_fd != fd) {
      close(out_fd);
    }
    rc = sslConnectionSetHostName(&conn, u.host.c_str(), static_cast<u32>(u.host.size()));
    if (R_FAILED(rc)) {
      cleanup();
      resp.error = "ssl sni failed";
      return false;
    }
    sslConnectionSetVerifyOption(&conn, SslVerifyOption_PeerCa | SslVerifyOption_HostName);
    rc = sslConnectionDoHandshake(&conn, nullptr, nullptr, nullptr, 0);
    if (R_FAILED(rc)) {
      REXLOG_WARN("[updater] TLS handshake to {} failed: 0x{:X}", u.host, rc);
      cleanup();
      resp.error = "TLS handshake failed";
      return false;
    }

    std::string req = "GET " + u.path + " HTTP/1.1\r\nHost: " + u.host +
                      "\r\nUser-Agent: fc3-nx\r\nAccept: " + std::string(accept_hdr ? accept_hdr : "*/*") +
                      "\r\nConnection: close\r\n\r\n";

    size_t sent = 0;
    while (sent < req.size()) {
      u32 w = 0;
      rc = sslConnectionWrite(&conn, req.data() + sent, static_cast<u32>(req.size() - sent), &w);
      if (R_FAILED(rc) || w == 0) {
        cleanup();
        resp.error = "write failed";
        return false;
      }
      sent += w;
    }

    // Read headers
    std::string hdr_buf;
    hdr_buf.reserve(4096);
    std::vector<uint8_t> tmp(65536);
    size_t hdr_end = std::string::npos;
    std::vector<uint8_t> leftover;

    while (hdr_end == std::string::npos) {
      u32 got = 0;
      rc = sslConnectionRead(&conn, tmp.data(), 4096, &got);
      if (R_FAILED(rc) || got == 0) {
        cleanup();
        resp.error = "header read failed";
        return false;
      }
      hdr_buf.append(reinterpret_cast<const char*>(tmp.data()), got);
      hdr_end = hdr_buf.find("\r\n\r\n");
      if (hdr_buf.size() > 65536 && hdr_end == std::string::npos) {
        cleanup();
        resp.error = "headers too large";
        return false;
      }
    }

    const size_t body_start = hdr_end + 4;
    if (body_start < hdr_buf.size()) {
      leftover.assign(hdr_buf.begin() + body_start, hdr_buf.end());
    }

    // Parse status line & headers
    resp = HttpResponse{};
    size_t line_end = hdr_buf.find("\r\n");
    if (line_end != std::string::npos) {
      std::string status_line = hdr_buf.substr(0, line_end);
      size_t sp = status_line.find(' ');
      if (sp != std::string::npos) {
        resp.status = std::atoi(status_line.c_str() + sp + 1);
      }
    }

    size_t cur = (line_end == std::string::npos) ? hdr_end : (line_end + 2);
    while (cur < hdr_end) {
      size_t next = hdr_buf.find("\r\n", cur);
      if (next == std::string::npos || next > hdr_end) next = hdr_end;
      std::string line = hdr_buf.substr(cur, next - cur);
      size_t colon = line.find(':');
      if (colon != std::string::npos) {
        std::string key = line.substr(0, colon);
        for (char& c : key) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        std::string val = line.substr(colon + 1);
        while (!val.empty() && (val.front() == ' ' || val.front() == '\t')) val.erase(val.begin());
        if (key == "location") resp.location = val;
        else if (key == "content-length") resp.content_length = std::strtoull(val.c_str(), nullptr, 10);
        else if (key == "transfer-encoding") {
          std::string lv = val;
          for (char& c : lv) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
          if (lv.find("chunked") != std::string::npos) resp.chunked = true;
        }
      }
      cur = next + 2;
    }

    // Handle redirect
    if ((resp.status == 301 || resp.status == 302 || resp.status == 303 ||
         resp.status == 307 || resp.status == 308) && !resp.location.empty()) {
      current_url = resp.location;
      cleanup();
      continue;
    }

    if (resp.status < 200 || resp.status >= 300) {
      resp.error = "HTTP " + std::to_string(resp.status);
      cleanup();
      return false;
    }

    auto emit = [&](const uint8_t* data, size_t len) -> bool {
      if (len == 0) return true;
      if (sink) return sink(data, len, sink_user);
      resp.body.append(reinterpret_cast<const char*>(data), len);
      return true;
    };

    if (!resp.chunked) {
      if (!leftover.empty() && !emit(leftover.data(), leftover.size())) {
        cleanup();
        resp.error = "write cancelled";
        return false;
      }
      uint64_t total = leftover.size();
      while (resp.content_length == 0 || total < resp.content_length) {
        u32 got = 0;
        rc = sslConnectionRead(&conn, tmp.data(), static_cast<u32>(tmp.size()), &got);
        if (R_FAILED(rc) || got == 0) break;
        if (!emit(tmp.data(), got)) {
          cleanup();
          resp.error = "write cancelled";
          return false;
        }
        total += got;
      }
      cleanup();
      if (resp.content_length > 0 && total < resp.content_length) {
        resp.error = "truncated response";
        return false;
      }
      return true;
    } else {
      // Chunked transfer decoding
      std::vector<uint8_t> cbuf = std::move(leftover);
      auto ensure = [&](size_t need) -> bool {
        while (cbuf.size() < need) {
          u32 got = 0;
          rc = sslConnectionRead(&conn, tmp.data(), static_cast<u32>(tmp.size()), &got);
          if (R_FAILED(rc) || got == 0) return false;
          cbuf.insert(cbuf.end(), tmp.data(), tmp.data() + got);
        }
        return true;
      };
      for (;;) {
        // Find \r\n for chunk size line
        size_t crlf = std::string::npos;
        for (;;) {
          for (size_t i = 0; i + 1 < cbuf.size(); ++i) {
            if (cbuf[i] == '\r' && cbuf[i + 1] == '\n') {
              crlf = i;
              break;
            }
          }
          if (crlf != std::string::npos) break;
          if (!ensure(cbuf.size() + 1)) {
            cleanup();
            return true;
          }
        }
        std::string size_str(reinterpret_cast<const char*>(cbuf.data()), crlf);
        size_t chunk_len = static_cast<size_t>(std::strtoull(size_str.c_str(), nullptr, 16));
        cbuf.erase(cbuf.begin(), cbuf.begin() + crlf + 2);
        if (chunk_len == 0) break;
        while (chunk_len > 0) {
          if (cbuf.empty() && !ensure(1)) {
            cleanup();
            resp.error = "truncated chunk";
            return false;
          }
          size_t take = std::min(chunk_len, cbuf.size());
          if (!emit(cbuf.data(), take)) {
            cleanup();
            resp.error = "write cancelled";
            return false;
          }
          cbuf.erase(cbuf.begin(), cbuf.begin() + take);
          chunk_len -= take;
        }
        if (ensure(2)) cbuf.erase(cbuf.begin(), cbuf.begin() + 2);  // trailing \r\n
      }
      cleanup();
      return true;
    }
  }

  resp.error = "too many redirects";
  return false;
}

// Lightweight JSON helpers for GitHub releases/latest response.
bool ExtractJsonString(const std::string& json, size_t start, size_t end,
                       const char* key, std::string& out, size_t* next_pos = nullptr) {
  std::string pat = std::string("\"") + key + "\"";
  size_t pos = json.find(pat, start);
  if (pos == std::string::npos || pos >= end) return false;
  pos = json.find(':', pos + pat.size());
  if (pos == std::string::npos || pos >= end) return false;
  ++pos;
  while (pos < end && std::isspace(static_cast<unsigned char>(json[pos]))) ++pos;
  if (pos >= end || json[pos] != '"') return false;
  ++pos;
  out.clear();
  while (pos < end && json[pos] != '"') {
    if (json[pos] == '\\' && pos + 1 < end) {
      ++pos;
      char c = json[pos];
      if (c == 'n') out.push_back('\n');
      else if (c == 'r') out.push_back('\r');
      else if (c == 't') out.push_back('\t');
      else out.push_back(c);
    } else {
      out.push_back(json[pos]);
    }
    ++pos;
  }
  if (next_pos) *next_pos = (pos < end) ? (pos + 1) : end;
  return true;
}

bool ExtractJsonUint64(const std::string& json, size_t start, size_t end,
                       const char* key, uint64_t& out) {
  std::string pat = std::string("\"") + key + "\"";
  size_t pos = json.find(pat, start);
  if (pos == std::string::npos || pos >= end) return false;
  pos = json.find(':', pos + pat.size());
  if (pos == std::string::npos || pos >= end) return false;
  ++pos;
  while (pos < end && std::isspace(static_cast<unsigned char>(json[pos]))) ++pos;
  if (pos >= end || !std::isdigit(static_cast<unsigned char>(json[pos]))) return false;
  out = std::strtoull(json.c_str() + pos, nullptr, 10);
  return true;
}

struct AssetInfo {
  std::string name;
  std::string url;
  std::string sha256;
  uint64_t size = 0;
};

bool ParseGithubLatestRelease(const std::string& json, std::string& tag_out, AssetInfo& best_asset) {
  if (!ExtractJsonString(json, 0, json.size(), "tag_name", tag_out)) return false;

  size_t assets_pos = json.find("\"assets\"");
  if (assets_pos == std::string::npos) return false;
  size_t arr_start = json.find('[', assets_pos);
  if (arr_start == std::string::npos) return false;

  AssetInfo nro_asset;
  AssetInfo zip_asset;

  size_t cur = arr_start + 1;
  while (cur < json.size()) {
    size_t obj_start = json.find('{', cur);
    if (obj_start == std::string::npos) break;
    // Find matching '}' accounting for strings and nested objects
    int depth = 0;
    bool in_str = false;
    size_t obj_end = obj_start;
    for (size_t i = obj_start; i < json.size(); ++i) {
      char c = json[i];
      if (in_str) {
        if (c == '\\' && i + 1 < json.size()) { ++i; continue; }
        if (c == '"') in_str = false;
      } else {
        if (c == '"') in_str = true;
        else if (c == '{') ++depth;
        else if (c == '}') {
          if (--depth == 0) { obj_end = i; break; }
        }
      }
    }
    if (obj_end <= obj_start) break;

    AssetInfo a;
    ExtractJsonString(json, obj_start, obj_end, "name", a.name);
    ExtractJsonString(json, obj_start, obj_end, "browser_download_url", a.url);
    ExtractJsonUint64(json, obj_start, obj_end, "size", a.size);
    std::string digest;
    if (ExtractJsonString(json, obj_start, obj_end, "digest", digest)) {
      if (digest.rfind("sha256:", 0) == 0) a.sha256 = digest.substr(7);
    }

    if (!a.name.empty() && !a.url.empty()) {
      if (a.name == FC3_UPD_NRO) {
        nro_asset = a;
      } else if (a.name.size() > 4 && a.name.compare(a.name.size() - 4, 4, ".zip") == 0) {
        if (zip_asset.name.empty() || a.name.find("F-Cry3-NX") != std::string::npos) {
          zip_asset = a;
        }
      }
    }
    cur = obj_end + 1;
    // Stop at end of assets array
    size_t next_bracket = json.find_first_of("{]", cur);
    if (next_bracket == std::string::npos || json[next_bracket] == ']') break;
  }

  if (!nro_asset.url.empty()) {
    best_asset = nro_asset;
    return true;
  }
  if (!zip_asset.url.empty()) {
    best_asset = zip_asset;
    return true;
  }
  return false;
}

std::string HexSha256(const uint8_t hash[SHA256_HASH_SIZE]) {
  static constexpr char kHex[] = "0123456789abcdef";
  std::string out(64, '0');
  for (int i = 0; i < SHA256_HASH_SIZE; ++i) {
    out[i * 2 + 0] = kHex[(hash[i] >> 4) & 0xF];
    out[i * 2 + 1] = kHex[hash[i] & 0xF];
  }
  return out;
}

bool HashFileSha256(const char* path, std::string& hex_out) {
  FILE* f = std::fopen(path, "rb");
  if (!f) return false;
  Sha256Context sha;
  sha256ContextCreate(&sha);
  std::vector<uint8_t> buf(65536);
  size_t n = 0;
  while ((n = std::fread(buf.data(), 1, buf.size(), f)) > 0) {
    sha256ContextUpdate(&sha, buf.data(), n);
  }
  std::fclose(f);
  uint8_t hash[SHA256_HASH_SIZE];
  sha256ContextGetHash(&sha, hash);
  hex_out = HexSha256(hash);
  return true;
}

bool EqualIgnoreCase(const std::string& a, const std::string& b) {
  if (a.size() != b.size()) return false;
  for (size_t i = 0; i < a.size(); ++i) {
    if (std::tolower(static_cast<unsigned char>(a[i])) !=
        std::tolower(static_cast<unsigned char>(b[i]))) return false;
  }
  return true;
}

// Minimal ZIP reader using zlib (already linked via -lz).
struct ZipEntry {
  std::string name;
  uint16_t method = 0;
  uint32_t comp_size = 0;
  uint32_t uncomp_size = 0;
  uint32_t local_header_offset = 0;
};

inline uint16_t Rd16(const uint8_t* p) { return uint16_t(p[0]) | (uint16_t(p[1]) << 8); }
inline uint32_t Rd32(const uint8_t* p) {
  return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) | (uint32_t(p[3]) << 24);
}

bool ReadZipDirectory(FILE* f, std::vector<ZipEntry>& entries) {
  std::fseek(f, 0, SEEK_END);
  long fsize = std::ftell(f);
  if (fsize < 22) return false;

  long tail_len = std::min<long>(fsize, 65557);
  std::vector<uint8_t> tail(static_cast<size_t>(tail_len));
  std::fseek(f, fsize - tail_len, SEEK_SET);
  if (std::fread(tail.data(), 1, tail.size(), f) != tail.size()) return false;

  long eocd_pos = -1;
  for (long i = tail_len - 22; i >= 0; --i) {
    if (Rd32(tail.data() + i) == 0x06054b50u) {
      eocd_pos = i;
      break;
    }
  }
  if (eocd_pos < 0) return false;

  const uint16_t count = Rd16(tail.data() + eocd_pos + 10);
  const uint32_t cd_size = Rd32(tail.data() + eocd_pos + 12);
  const uint32_t cd_off = Rd32(tail.data() + eocd_pos + 16);

  std::vector<uint8_t> cd(cd_size);
  std::fseek(f, static_cast<long>(cd_off), SEEK_SET);
  if (std::fread(cd.data(), 1, cd.size(), f) != cd.size()) return false;

  size_t pos = 0;
  entries.clear();
  for (uint16_t i = 0; i < count && pos + 46 <= cd.size(); ++i) {
    if (Rd32(cd.data() + pos) != 0x02014b50u) break;
    ZipEntry e;
    e.method = Rd16(cd.data() + pos + 10);
    e.comp_size = Rd32(cd.data() + pos + 20);
    e.uncomp_size = Rd32(cd.data() + pos + 24);
    uint16_t nlen = Rd16(cd.data() + pos + 28);
    uint16_t xlen = Rd16(cd.data() + pos + 30);
    uint16_t clen = Rd16(cd.data() + pos + 32);
    e.local_header_offset = Rd32(cd.data() + pos + 42);
    if (pos + 46 + nlen > cd.size()) break;
    e.name.assign(reinterpret_cast<const char*>(cd.data() + pos + 46), nlen);
    entries.push_back(std::move(e));
    pos += 46 + nlen + xlen + clen;
  }
  return !entries.empty();
}

bool ExtractZipEntryToFile(FILE* zf, const ZipEntry& e, const char* out_path,
                           std::string& sha256_out, bool report_progress) {
  uint8_t lfh[30];
  std::fseek(zf, static_cast<long>(e.local_header_offset), SEEK_SET);
  if (std::fread(lfh, 1, 30, zf) != 30 || Rd32(lfh) != 0x04034b50u) return false;
  uint16_t nlen = Rd16(lfh + 26);
  uint16_t xlen = Rd16(lfh + 28);
  std::fseek(zf, static_cast<long>(e.local_header_offset) + 30 + nlen + xlen, SEEK_SET);

  FILE* out = std::fopen(out_path, "wb");
  if (!out) return false;

  Sha256Context sha;
  sha256ContextCreate(&sha);
  std::vector<uint8_t> in_buf(65536);
  std::vector<uint8_t> out_buf(65536);
  uint64_t written = 0;
  auto last_ui = std::chrono::steady_clock::now();

  bool ok = false;
  if (e.method == 0) {
    uint32_t rem = e.comp_size;
    ok = true;
    while (rem > 0) {
      size_t want = std::min<size_t>(rem, in_buf.size());
      size_t got = std::fread(in_buf.data(), 1, want, zf);
      if (got == 0) { ok = false; break; }
      if (std::fwrite(in_buf.data(), 1, got, out) != got) { ok = false; break; }
      sha256ContextUpdate(&sha, in_buf.data(), got);
      rem -= static_cast<uint32_t>(got);
      written += got;
      if (report_progress && e.uncomp_size > 0) {
        auto now = std::chrono::steady_clock::now();
        if (now - last_ui >= std::chrono::milliseconds(200)) {
          last_ui = now;
          std::lock_guard<std::mutex> lk(G().mtx);
          G().progreso = static_cast<float>(written) / static_cast<float>(e.uncomp_size);
          MarcarDirty();
        }
      }
    }
  } else if (e.method == 8) {
    z_stream zs{};
    if (inflateInit2(&zs, -MAX_WBITS) == Z_OK) {
      uint32_t rem = e.comp_size;
      int zret = Z_OK;
      ok = true;
      while (zret != Z_STREAM_END) {
        if (zs.avail_in == 0) {
          if (rem == 0) { ok = false; break; }
          size_t want = std::min<size_t>(rem, in_buf.size());
          size_t got = std::fread(in_buf.data(), 1, want, zf);
          if (got == 0) { ok = false; break; }
          rem -= static_cast<uint32_t>(got);
          zs.next_in = in_buf.data();
          zs.avail_in = static_cast<uInt>(got);
        }
        zs.next_out = out_buf.data();
        zs.avail_out = static_cast<uInt>(out_buf.size());
        zret = inflate(&zs, Z_NO_FLUSH);
        if (zret != Z_OK && zret != Z_STREAM_END) { ok = false; break; }
        size_t have = out_buf.size() - zs.avail_out;
        if (have > 0) {
          if (std::fwrite(out_buf.data(), 1, have, out) != have) { ok = false; break; }
          sha256ContextUpdate(&sha, out_buf.data(), have);
          written += have;
          if (report_progress && e.uncomp_size > 0) {
            auto now = std::chrono::steady_clock::now();
            if (now - last_ui >= std::chrono::milliseconds(200)) {
              last_ui = now;
              std::lock_guard<std::mutex> lk(G().mtx);
              G().progreso = static_cast<float>(written) / static_cast<float>(e.uncomp_size);
              MarcarDirty();
            }
          }
        }
      }
      inflateEnd(&zs);
    }
  }

  if (std::fclose(out) != 0) ok = false;  // a full card may only show here
  if (!ok || written != e.uncomp_size) {
    std::remove(out_path);
    return false;
  }
  uint8_t hash[SHA256_HASH_SIZE];
  sha256ContextGetHash(&sha, hash);
  sha256_out = HexSha256(hash);
  return true;
}

bool ExtractZipEntryToString(FILE* zf, const ZipEntry& e, std::string& out_str) {
  const std::string tmp = std::string(kBaseDir) + "/.fc3_sums.tmp";
  std::string dummy_sha;
  if (!ExtractZipEntryToFile(zf, e, tmp.c_str(), dummy_sha, false)) return false;
  FILE* f = std::fopen(tmp.c_str(), "rb");
  if (!f) { std::remove(tmp.c_str()); return false; }
  std::fseek(f, 0, SEEK_END);
  long sz = std::ftell(f);
  std::fseek(f, 0, SEEK_SET);
  out_str.resize(sz > 0 ? static_cast<size_t>(sz) : 0);
  if (sz > 0) std::fread(out_str.data(), 1, out_str.size(), f);
  std::fclose(f);
  std::remove(tmp.c_str());
  return true;
}

std::string FindShaInSums(const std::string& sums, const std::string& target_path) {
  size_t pos = 0;
  while (pos < sums.size()) {
    size_t nl = sums.find('\n', pos);
    if (nl == std::string::npos) nl = sums.size();
    std::string line = sums.substr(pos, nl - pos);
    while (!line.empty() && (line.back() == '\r' || line.back() == ' ')) line.pop_back();
    if (line.size() > 65 && line.find(target_path) != std::string::npos) {
      return line.substr(0, 64);
    }
    pos = nl + 1;
  }
  return "";
}

void HiloComprobacion() {
  if (!*kGithubRepo) {  // this game has no published releases yet: nothing to ask, nothing newer
    {
      std::lock_guard<std::mutex> lk(G().mtx);
      G().estado = EstadoActualizacion::kActualizado;
    }
    G().check_done.store(true, std::memory_order_release);
    MarcarDirty();
    return;
  }

  if (!TieneInternet()) {
    {
      std::lock_guard<std::mutex> lk(G().mtx);
      G().estado = EstadoActualizacion::kSinRed;
    }
    G().check_done.store(true, std::memory_order_release);
    MarcarDirty();
    REXLOG_INFO("[updater] offline (nifm), skipping GitHub check");
    return;
  }

  AsegurarSockets();
  const std::string api_url = std::string("https://api.github.com/repos/") +
                              kGithubOwner + "/" + kGithubRepo + "/releases/latest";
  HttpResponse resp;
  if (!HttpsGet(api_url, "application/vnd.github+json", 2000, 4000, resp, nullptr, nullptr)) {
    {
      std::lock_guard<std::mutex> lk(G().mtx);
      G().estado = EstadoActualizacion::kError;
      G().error_texto = resp.error;
    }
    G().check_done.store(true, std::memory_order_release);
    MarcarDirty();
    REXLOG_WARN("[updater] GitHub check failed: {}", resp.error);
    return;
  }

  std::string tag;
  AssetInfo asset;
  if (!ParseGithubLatestRelease(resp.body, tag, asset)) {
    {
      std::lock_guard<std::mutex> lk(G().mtx);
      G().estado = EstadoActualizacion::kError;
      G().error_texto = "invalid release JSON";
    }
    G().check_done.store(true, std::memory_order_release);
    MarcarDirty();
    REXLOG_WARN("[updater] failed to parse GitHub release JSON");
    return;
  }

  const std::string clean_tag = StripLeadingV(tag);
  const int cmp = CompararVersiones(FC3_APP_VERSION, clean_tag);
  {
    std::lock_guard<std::mutex> lk(G().mtx);
    if (cmp < 0) {
      G().estado = EstadoActualizacion::kDisponible;
      G().version_nueva = clean_tag;
      G().asset_name = asset.name;
      G().asset_url = asset.url;
      G().asset_sha256 = asset.sha256;
      G().asset_size = asset.size;
      REXLOG_INFO("[updater] update available: {} -> {} ({}, {} B)",
                  FC3_APP_VERSION, clean_tag, asset.name, asset.size);
    } else {
      G().estado = EstadoActualizacion::kActualizado;
      REXLOG_INFO("[updater] up to date (current {}, latest {})", FC3_APP_VERSION, clean_tag);
    }
  }
  G().check_done.store(true, std::memory_order_release);
  MarcarDirty();
}

struct DownloadSinkCtx {
  FILE* file = nullptr;
  Sha256Context sha{};
  uint64_t written = 0;
  uint64_t expected = 0;
  std::chrono::steady_clock::time_point last_ui;
};

bool DownloadSink(const uint8_t* data, size_t len, void* user) {
  auto* ctx = static_cast<DownloadSinkCtx*>(user);
  if (std::fwrite(data, 1, len, ctx->file) != len) return false;
  sha256ContextUpdate(&ctx->sha, data, len);
  ctx->written += len;

  auto now = std::chrono::steady_clock::now();
  if (now - ctx->last_ui >= std::chrono::milliseconds(250)) {
    ctx->last_ui = now;
    std::lock_guard<std::mutex> lk(G().mtx);
    G().descargado = ctx->written;
    if (ctx->expected > 0) {
      G().progreso = static_cast<float>(ctx->written) / static_cast<float>(ctx->expected);
    }
    MarcarDirty();
  }
  return true;
}

void HiloDescargaEInstalacion() {
  std::string url, name, expected_sha;
  uint64_t expected_size = 0;
  {
    std::lock_guard<std::mutex> lk(G().mtx);
    url = G().asset_url;
    name = G().asset_name;
    expected_sha = G().asset_sha256;
    expected_size = G().asset_size;
    G().estado = EstadoActualizacion::kDescargando;
    G().descargado = 0;
    G().progreso = 0.0f;
    G().error_texto.clear();
  }
  MarcarDirty();

  const bool is_zip = (name.size() > 4 && name.compare(name.size() - 4, 4, ".zip") == 0);
  const std::string dl_tmp = is_zip ? (std::string(kBaseDir) + "/fc3.update.zip.tmp")
                                    : (std::string(kBaseDir) + "/" FC3_UPD_NRO ".download.tmp");
  const std::string nro_tmp = std::string(kBaseDir) + "/" FC3_UPD_NRO ".download.tmp";

  auto fail = [&](const std::string& msg) {
    std::remove(dl_tmp.c_str());
    std::remove(nro_tmp.c_str());
    {
      std::lock_guard<std::mutex> lk(G().mtx);
      G().estado = EstadoActualizacion::kError;
      G().error_texto = msg;
    }
    MarcarDirty();
    REXLOG_ERROR("[updater] install failed: {}", msg);
  };

  FILE* f = std::fopen(dl_tmp.c_str(), "wb");
  if (!f) { fail("cannot open tmp file"); return; }

  DownloadSinkCtx dctx{};
  dctx.file = f;
  sha256ContextCreate(&dctx.sha);
  dctx.expected = expected_size;
  dctx.last_ui = std::chrono::steady_clock::now();

  REXLOG_INFO("[updater] downloading {} ({} B)", url, expected_size);
  HttpResponse resp;
  bool ok = HttpsGet(url, "application/octet-stream", 10000, 30000, resp, DownloadSink, &dctx);
  std::fclose(f);
  if (!ok) { fail(resp.error.empty() ? "download failed" : resp.error); return; }

  if (expected_size > 0 && dctx.written != expected_size) {
    fail("size mismatch");
    return;
  }

  uint8_t dl_hash[SHA256_HASH_SIZE];
  sha256ContextGetHash(&dctx.sha, dl_hash);
  const std::string dl_sha = HexSha256(dl_hash);
  REXLOG_INFO("[updater] downloaded {} B, sha256={}", dctx.written, dl_sha);

  if (!expected_sha.empty() && !EqualIgnoreCase(dl_sha, expected_sha)) {
    fail("SHA-256 mismatch");
    return;
  }

  {
    std::lock_guard<std::mutex> lk(G().mtx);
    G().estado = EstadoActualizacion::kExtrayendo;
    G().progreso = 0.0f;
  }
  MarcarDirty();

#if defined(FC3_GAME_BD)
  std::vector<cambio::Reemplazo> cambios;  // library and cache that differ in this release, then the NRO
  auto fail_all = [&](const std::string& msg) {
    for (const auto& c : cambios) std::remove(c.nuevo.c_str());
    fail(msg);
  };
#endif

  if (is_zip) {
    FILE* zf = std::fopen(dl_tmp.c_str(), "rb");
    if (!zf) { fail("cannot reopen zip"); return; }

    std::vector<ZipEntry> entries;
    if (!ReadZipDirectory(zf, entries)) {
      std::fclose(zf);
      fail("invalid zip");
      return;
    }

    const ZipEntry* nro_entry = nullptr;
    const ZipEntry* sums_entry = nullptr;
    [[maybe_unused]] const ZipEntry* dslib_entry = nullptr;
    for (const auto& e : entries) {
      if (e.name == "switch/" FC3_UPD_DIR "/" FC3_UPD_NRO || e.name == FC3_UPD_NRO) nro_entry = &e;
      else if (e.name == "SHA256SUMS.txt") sums_entry = &e;
      else if (e.name == "switch/" FC3_UPD_DIR "/" FC3_UPD_LIB) dslib_entry = &e;
    }
    if (!nro_entry) {
      std::fclose(zf);
      fail("fc3.nro not in zip");
      return;
    }

    std::string sums_txt;
    if (sums_entry) ExtractZipEntryToString(zf, *sums_entry, sums_txt);

    std::string extracted_nro_sha;
    if (!ExtractZipEntryToFile(zf, *nro_entry, nro_tmp.c_str(), extracted_nro_sha, true)) {
      std::fclose(zf);
      fail("extract fc3.nro failed");
      return;
    }
    const std::string expected_nro_sha = FindShaInSums(sums_txt, FC3_UPD_NRO);
    if (!expected_nro_sha.empty() && !EqualIgnoreCase(extracted_nro_sha, expected_nro_sha)) {
      std::fclose(zf);
      fail("extracted NRO SHA-256 mismatch");
      return;
    }
    REXLOG_INFO("[updater] extracted fc3.nro ({} B, sha256={})", nro_entry->uncomp_size, extracted_nro_sha);

#if defined(FC3_GAME_BD)
    // Nothing of the running version is touched until every file that changed is extracted and checked.
    for (const char* nombre : {FC3_UPD_LIB, FC3_UPD_CACHE}) {
      const std::string en_zip = std::string("switch/" FC3_UPD_DIR "/") + nombre;
      const auto e = std::find_if(entries.begin(), entries.end(), [&](const ZipEntry& z) { return z.name == en_zip; });
      if (e == entries.end()) continue;  // a release may leave out what it does not change
      const std::string actual = std::string(kBaseDir) + "/" + nombre;
      const std::string esperado = FindShaInSums(sums_txt, nombre);
      std::string sha;
      if (!esperado.empty() && HashFileSha256(actual.c_str(), sha) && EqualIgnoreCase(sha, esperado)) {
        REXLOG_INFO("[updater] {} unchanged, skipping", nombre);
        continue;
      }
      cambios.push_back({actual + ".download.tmp", actual});
      if (!ExtractZipEntryToFile(zf, *e, cambios.back().nuevo.c_str(), sha, true) ||
          (!esperado.empty() && !EqualIgnoreCase(sha, esperado))) {
        std::fclose(zf);
        fail_all(std::string("extract ") + nombre + " failed");
        return;
      }
      REXLOG_INFO("[updater] extracted {} ({} B)", nombre, e->uncomp_size);
    }
#else
    // Update fc3dk_shaders.dslib ONLY if it actually changed in this release.
    if (dslib_entry) {
      const std::string expected_dslib_sha = FindShaInSums(sums_txt, FC3_UPD_LIB);
      std::string local_dslib_sha;
      bool need_dslib = true;
      if (!expected_dslib_sha.empty() && HashFileSha256(kShadersPath, local_dslib_sha)) {
        if (EqualIgnoreCase(local_dslib_sha, expected_dslib_sha)) {
          need_dslib = false;
          REXLOG_INFO("[updater] fc3dk_shaders.dslib unchanged, skipping");
        }
      }
      if (need_dslib) {
        const std::string dslib_tmp = std::string(kBaseDir) + "/" FC3_UPD_LIB ".download.tmp";
        std::string extracted_dslib_sha;
        if (ExtractZipEntryToFile(zf, *dslib_entry, dslib_tmp.c_str(), extracted_dslib_sha, false)) {
          if (expected_dslib_sha.empty() || EqualIgnoreCase(extracted_dslib_sha, expected_dslib_sha)) {
            const std::string dslib_prev = std::string(kShadersPath) + ".prev";
            std::remove(dslib_prev.c_str());
            std::rename(kShadersPath, dslib_prev.c_str());
            if (std::rename(dslib_tmp.c_str(), kShadersPath) != 0) {
              std::rename(dslib_prev.c_str(), kShadersPath);
              std::remove(dslib_tmp.c_str());
            } else {
              REXLOG_INFO("[updater] updated fc3dk_shaders.dslib");
            }
          } else {
            std::remove(dslib_tmp.c_str());
          }
        }
      }
    }

#endif

    std::fclose(zf);
    std::remove(dl_tmp.c_str());
  }

#if defined(FC3_GAME_BD)
  // A .prev left by an older update does not belong to the version saved now: "restore" would mix them.
  for (const char* nombre : {FC3_UPD_LIB, FC3_UPD_CACHE}) {
    std::remove((std::string(kBaseDir) + "/" + nombre + ".prev").c_str());
  }
  cambios.push_back({nro_tmp, kNroPath});
  if (std::string archivo; !cambio::Instalar(cambios, archivo)) {
    fail_all("cannot replace " + archivo);
    return;
  }
#else
  // Atomic swap of fc3.nro (keep fc3.nro.prev backup; never touch fc3.toml or saves)
  const std::string nro_prev = std::string(kNroPath) + ".prev";
  std::remove(nro_prev.c_str());
  if (std::rename(kNroPath, nro_prev.c_str()) != 0) {
    fail("cannot backup current fc3.nro");
    return;
  }
  if (std::rename(nro_tmp.c_str(), kNroPath) != 0) {
    std::rename(nro_prev.c_str(), kNroPath);
    fail("cannot install new fc3.nro");
    return;
  }
#endif

  {
    std::lock_guard<std::mutex> lk(G().mtx);
    G().estado = EstadoActualizacion::kCompletado;
    G().progreso = 1.0f;
  }
  MarcarDirty();
  REXLOG_INFO("[updater] update installed successfully -> {}", kNroPath);
}

#endif  // __SWITCH__

}  // namespace

int CompararVersiones(const std::string& a, const std::string& b) {
  const ParsedVersion va = ParseVersion(a);
  const ParsedVersion vb = ParseVersion(b);
  if (va.major != vb.major) return (va.major < vb.major) ? -1 : 1;
  if (va.minor != vb.minor) return (va.minor < vb.minor) ? -1 : 1;
  if (va.patch != vb.patch) return (va.patch < vb.patch) ? -1 : 1;
  if (va.suffix != vb.suffix) return (va.suffix < vb.suffix) ? -1 : 1;
  return 0;
}

void IniciarComprobacionActualizacion() {
#if defined(__SWITCH__)
  if (!REXCVAR_GET(fc3_check_updates)) return;
  if (G().check_started.exchange(true, std::memory_order_acq_rel)) return;
  {
    std::lock_guard<std::mutex> lk(G().mtx);
    G().estado = EstadoActualizacion::kComprobando;
  }
  try {
    G().check_thread = std::thread(HiloComprobacion);
  } catch (...) {
    std::lock_guard<std::mutex> lk(G().mtx);
    G().estado = EstadoActualizacion::kError;
    G().error_texto = "thread start failed";
    G().check_done.store(true, std::memory_order_release);
    MarcarDirty();
  }
#endif
}

void LlenarConfigPantallaCarga(ConfigPantallaCarga& cfg, bool ruso) {
  static thread_local std::string s_ver_nueva;
  static thread_local std::string s_err;
  std::lock_guard<std::mutex> lk(G().mtx);
  cfg.ruso = ruso;
#if defined(FC3_GAME_BD)
  cfg.idioma = bdmenu::IdiomaDelSistema();
#endif
  cfg.version_actual = FC3_APP_VERSION;
  cfg.modo = G().modo;
  cfg.estado = G().estado;
  s_ver_nueva = G().version_nueva;
  s_err = G().error_texto;
  cfg.version_nueva = s_ver_nueva.c_str();
  cfg.tamano_mb = static_cast<uint32_t>((G().asset_size + (1024ull * 1024ull - 1)) / (1024ull * 1024ull));
  cfg.descargado_mb = static_cast<uint32_t>(G().descargado / (1024ull * 1024ull));
  cfg.progreso = G().progreso;
  cfg.anim_fase = G().anim_fase;
  cfg.y_presionado = G().y_presionado;
  cfg.error_texto = s_err.c_str();
}

bool ConsumirRedibujarPantallaCarga() {
  return G().dirty.exchange(false, std::memory_order_acq_rel);
}

bool HayActualizacionDisponible() {
  std::lock_guard<std::mutex> lk(G().mtx);
  return G().estado == EstadoActualizacion::kDisponible;
}

#if defined(FC3_GAME_BD) && defined(__SWITCH__)
// For the settings menu, which draws the states itself (LlenarConfigPantallaCarga). Both run in their own threads.
void ComprobarActualizacionAhora() {
  {
    std::lock_guard<std::mutex> lk(G().mtx);
    const EstadoActualizacion e = G().estado;
    // Being checked, or a result that is still good
    if (e == EstadoActualizacion::kComprobando || e == EstadoActualizacion::kDisponible ||
        e == EstadoActualizacion::kDescargando || e == EstadoActualizacion::kExtrayendo ||
        e == EstadoActualizacion::kCompletado) {
      return;
    }
    G().estado = EstadoActualizacion::kComprobando;
    G().error_texto.clear();
  }
  if (G().check_thread.joinable()) G().check_thread.join();  // it ended: the state above was a final one
  G().check_started.store(true, std::memory_order_release);
  try {
    G().check_thread = std::thread(HiloComprobacion);
  } catch (...) {
    std::lock_guard<std::mutex> lk(G().mtx);
    G().estado = EstadoActualizacion::kError;
    G().error_texto = "thread start failed";
  }
}

void InstalarActualizacionAhora() {
  {
    std::lock_guard<std::mutex> lk(G().mtx);
    if (G().estado != EstadoActualizacion::kDisponible) return;
    G().estado = EstadoActualizacion::kDescargando;  // before the thread starts, so a second press does nothing
  }
  if (G().install_thread.joinable()) G().install_thread.join();
  try {
    G().install_thread = std::thread(HiloDescargaEInstalacion);
  } catch (...) {
    std::lock_guard<std::mutex> lk(G().mtx);
    G().estado = EstadoActualizacion::kError;
    G().error_texto = "thread start failed";
  }
}

void EsperarHilosActualizacion() {
  if (G().check_thread.joinable()) G().check_thread.join();
  if (G().install_thread.joinable()) G().install_thread.join();
}
#endif

bool EjecutarFlujoActualizacionInicio(Presenter* presenter) {
#if defined(__SWITCH__)
  if (!presenter || !PantallaCargaActiva()) return false;

  padConfigureInput(1, HidNpadStyleSet_NpadStandard);
  PadState pad;
  padInitializeDefault(&pad);

  auto repaint_if_dirty = [&]() {
    if (G().dirty.load(std::memory_order_acquire)) {
      presenter->PaintFromUIThread(true);
    }
  };

  // Refresh Screen 1 if background check already finished (e.g. showing "Update 1.6 available").
  repaint_if_dirty();

  // Check if Y is already held right now (0 ms delay on normal boot when offline/up-to-date).
  padUpdate(&pad);
  bool open_modal = (padGetButtons(&pad) & HidNpadButton_Y) != 0;

  // If a newer release WAS found, give a brief 2.0s reaction window on Screen 1 so the player
  // can see the amber "Update X.Y available" banner and press/hold Y before the game starts.
  if (!open_modal && HayActualizacionDisponible()) {
    const auto deadline = std::chrono::steady_clock::now() + std::chrono::milliseconds(2000);
    auto y_since = std::chrono::steady_clock::time_point{};
    while (std::chrono::steady_clock::now() < deadline && appletMainLoop()) {
      padUpdate(&pad);
      const u64 held = padGetButtons(&pad);
      if (held & HidNpadButton_Y) {
        if (y_since == std::chrono::steady_clock::time_point{}) {
          y_since = std::chrono::steady_clock::now();
          std::lock_guard<std::mutex> lk(G().mtx);
          G().y_presionado = true;
          MarcarDirty();
        }
        repaint_if_dirty();
        if (std::chrono::steady_clock::now() - y_since >= std::chrono::milliseconds(350)) {
          open_modal = true;
          break;
        }
      } else {
        y_since = std::chrono::steady_clock::time_point{};
      }
      svcSleepThread(16'000'000ULL);
    }
  }

  if (!open_modal) return false;

#if defined(FC3_GAME_BD)
  // Blood Dragon: Y opens the settings menu, and the updater is one of its rows.
  return bdmenu::EjecutarMenu(presenter);
#else
  // Enter Screen 2 (UPDATE modal)
  if (!G().check_started.exchange(true, std::memory_order_acq_rel)) {
    {
      std::lock_guard<std::mutex> lk(G().mtx);
      G().estado = EstadoActualizacion::kComprobando;
    }
    try {
      G().check_thread = std::thread(HiloComprobacion);
    } catch (...) {
      std::lock_guard<std::mutex> lk(G().mtx);
      G().estado = EstadoActualizacion::kError;
      G().error_texto = "thread start failed";
      G().check_done.store(true, std::memory_order_release);
      MarcarDirty();
    }
  }
  {
    std::lock_guard<std::mutex> lk(G().mtx);
    G().modo = ModoPantallaCarga::kActualizacion;
    G().y_presionado = false;
  }
  MarcarDirty();
  presenter->PaintFromUIThread(true);

  // Modal loop (with smooth spinner tick during kComprobando)
  auto last_spin = std::chrono::steady_clock::now();
  while (appletMainLoop()) {
    padUpdate(&pad);
    const u64 down = padGetButtonsDown(&pad);

    EstadoActualizacion st;
    {
      std::lock_guard<std::mutex> lk(G().mtx);
      st = G().estado;
    }
    if (st == EstadoActualizacion::kComprobando) {
      auto now = std::chrono::steady_clock::now();
      if (now - last_spin >= std::chrono::milliseconds(65)) {
        last_spin = now;
        {
          std::lock_guard<std::mutex> lk(G().mtx);
          G().anim_fase = std::fmod(G().anim_fase + 0.06f, 1.0f);
        }
        MarcarDirty();
      }
    }
    repaint_if_dirty();

    if (st == EstadoActualizacion::kDisponible) {
      if (down & HidNpadButton_A) {
        if (!G().install_started.exchange(true, std::memory_order_acq_rel)) {
          try {
            G().install_thread = std::thread(HiloDescargaEInstalacion);
          } catch (...) {
            std::lock_guard<std::mutex> lk(G().mtx);
            G().estado = EstadoActualizacion::kError;
            G().error_texto = "thread start failed";
            MarcarDirty();
          }
        }
      } else if (down & HidNpadButton_B) {
        break;  // NOT NOW -> continue normal game launch
      }
    } else if (st == EstadoActualizacion::kCompletado) {
      if (down & HidNpadButton_A) {
        if (G().check_thread.joinable()) G().check_thread.join();
        if (G().install_thread.joinable()) G().install_thread.join();
        return true;  // signal caller to cleanly exit via __nx_applet_exit_mode = 1
      }
    } else if (st == EstadoActualizacion::kActualizado ||
               st == EstadoActualizacion::kSinRed ||
               st == EstadoActualizacion::kError) {
      if (down & HidNpadButton_B) {
        break;  // CONTINUE -> continue normal game launch
      }
    }
    svcSleepThread(16'000'000ULL);
  }

  // Return to Screen 1 while game finishes launching
  {
    std::lock_guard<std::mutex> lk(G().mtx);
    G().modo = ModoPantallaCarga::kInicio;
  }
  MarcarDirty();
  presenter->PaintFromUIThread(true);
  return false;
#endif  // FC3_GAME_BD
#else
  (void)presenter;
  return false;
#endif
}

}  // namespace rex::ui
