/*
 * @Author: DI JUNKUN
 * @Date: 2026-12-22
 * Copyright (c) 2026 by DI JUNKUN, All Rights Reserved.
 */

#include "release_check.h"

#include <nlohmann/json.hpp>

#include <filesystem>

#include <app_version.h>
#include <httplib.h>

namespace steerdesk::release {
namespace {

// The signaling host may be stored as host, host/path or a secure URL.
std::string Authority(const std::string& host, int port) {
  std::string authority = host;
  if (const auto scheme = authority.find("://"); scheme != std::string::npos)
    authority.erase(0, scheme + 3);
  if (const auto path = authority.find('/'); path != std::string::npos)
    authority.erase(path);
  if (authority.empty()) return {};
  if (port > 0 && authority.find(':') == std::string::npos)
    authority += ":" + std::to_string(port);
  return authority;
}

// The bundled OpenSSL has no usable default verify paths, and Windows loads
// its own root store, so resolve an explicit bundle on Unix platforms.
std::string CaBundlePath() {
#if defined(__APPLE__)
  static const char* kCandidates[] = {"/etc/ssl/cert.pem"};
#elif defined(__linux__)
  static const char* kCandidates[] = {
      "/etc/ssl/certs/ca-certificates.crt", "/etc/pki/tls/certs/ca-bundle.crt",
      "/etc/ssl/ca-bundle.pem",
      "/etc/pki/ca-trust/extracted/pem/tls-ca-bundle.pem", "/etc/ssl/cert.pem"};
#else
  static const char* kCandidates[] = {};
#endif
  for (const char* path : kCandidates) {
    std::error_code error;
    if (std::filesystem::exists(path, error)) return path;
  }
  return {};
}

std::string Field(const nlohmann::json& item, const char* key) {
  const auto it = item.find(key);
  return it != item.end() && it->is_string() ? it->get<std::string>()
                                             : std::string{};
}

std::string DisplayVersion(std::string version) {
  if (!version.empty() && (version.front() == 'v' || version.front() == 'V'))
    version.erase(0, 1);
  return version;
}

}  // namespace

const char* PlatformKey() {
#if defined(_WIN32)
  return "windows";
#elif defined(__APPLE__)
  return "macos";
#else
  return "linux";
#endif
}

Result ParsePayload(const std::string& body) {
  Result result;
  const auto json = nlohmann::json::parse(body, nullptr, false);
  if (json.is_discarded() || !json.is_object()) {
    result.status = Status::invalid;
    return result;
  }
  const auto platforms = json.find("platforms");
  if (platforms == json.end() || !platforms->is_array()) {
    result.status = Status::invalid;
    return result;
  }
  result.status = Status::reachable;
  for (const auto& item : *platforms) {
    if (!item.is_object() || Field(item, "platform") != PlatformKey()) continue;
    Release release;
    release.platform = PlatformKey();
    release.version = DisplayVersion(Field(item, "latest_version"));
    release.min_supported = DisplayVersion(Field(item, "min_supported_version"));
    release.notes = Field(item, "release_notes");
    release.download_url = Field(item, "download_url");
    if (const auto published = item.find("published_at");
        published != item.end() && published->is_number())
      release.published_at = published->get<std::int64_t>();
    if (!IsValidAppVersion(release.version)) continue;
    result.has_release = true;
    result.release = std::move(release);
    break;
  }
  return result;
}

Result Fetch(const std::string& host, int port) {
  Result result;
  const auto authority = Authority(host, port);
  if (authority.empty()) return result;

  httplib::Client client("https://" + authority);
  client.set_connection_timeout(5, 0);
  client.set_read_timeout(10, 0);
  client.set_follow_location(true);
  if (const auto ca = CaBundlePath(); !ca.empty()) client.set_ca_cert_path(ca);
  const auto response = client.Get("/api/version");
  if (!response || response->status != 200) return result;
  return ParsePayload(response->body);
}

}  // namespace steerdesk::release
