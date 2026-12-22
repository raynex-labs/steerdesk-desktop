/*
 * @Author: DI JUNKUN
 * @Date: 2026-12-22
 * Copyright (c) 2026 by DI JUNKUN, All Rights Reserved.
 */

#ifndef _RELEASE_CHECK_H_
#define _RELEASE_CHECK_H_

#include <cstdint>
#include <string>

namespace steerdesk::release {

// Platform keys understood by the server's client-release registry.
const char* PlatformKey();

struct Release {
  std::string platform;
  std::string version;
  std::string min_supported;
  std::string notes;
  std::string download_url;
  std::int64_t published_at = 0;
};

enum class Status {
  reachable,
  unreachable,
  invalid,
};

struct Result {
  Status status = Status::unreachable;
  // False when the server published nothing for this platform.
  bool has_release = false;
  Release release;
};

// Reads the server's public release registry (GET /api/version) over TLS.
// Blocks for the duration of the request; run it off the UI thread.
Result Fetch(const std::string& host, int port);

// Parses an /api/version payload for this platform. Exposed for tests.
Result ParsePayload(const std::string& body);

}  // namespace steerdesk::release

#endif
