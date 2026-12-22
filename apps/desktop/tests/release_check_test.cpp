/*
 * @Author: DI JUNKUN
 * @Date: 2026-12-22
 * Copyright (c) 2026 by DI JUNKUN, All Rights Reserved.
 */

#include <cstdio>
#include <string>

#include "gui/features/release/release_check.h"

namespace {

int failures = 0;

void Expect(bool condition, const char* what) {
  if (condition) return;
  std::fprintf(stderr, "FAILED: %s\n", what);
  ++failures;
}

}  // namespace

int main() {
  using namespace steerdesk::release;

  {
    const auto result = ParsePayload(R"({"platforms":[]})");
    Expect(result.status == Status::reachable, "empty catalog is reachable");
    Expect(!result.has_release, "empty catalog has no release");
  }
  {
    const auto platform = std::string(PlatformKey());
    const std::string body =
        "{\"platforms\":[{\"platform\":\"" + platform + "\"," +
        "\"latest_version\":\"v1.2.3\"," +
        "\"min_supported_version\":\"1.0.0\"," +
        "\"download_url\":\"https://download.example.com/app.dmg\"," +
        "\"release_notes\":\"修复远程会话恢复问题\"," +
        "\"published_at\":1766361600}]}";
    const auto result = ParsePayload(body);
    Expect(result.status == Status::reachable, "entry is reachable");
    Expect(result.has_release, "entry is found");
    Expect(result.release.version == "1.2.3", "leading v is stripped");
    Expect(result.release.min_supported == "1.0.0", "minimum version is read");
    Expect(result.release.notes == "修复远程会话恢复问题", "notes are read");
    Expect(result.release.download_url == "https://download.example.com/app.dmg",
           "download url is read");
    Expect(result.release.published_at == 1766361600, "publish time is read");
  }
  {
    const auto result = ParsePayload(R"({"platforms":[{"platform":"other"}]})");
    Expect(result.status == Status::reachable, "other platforms are reachable");
    Expect(!result.has_release, "other platforms do not match");
  }
  {
    const auto platform = std::string(PlatformKey());
    const std::string body = "{\"platforms\":[{\"platform\":\"" + platform +
        "\",\"latest_version\":\"not-a-version\"}]}";
    const auto result = ParsePayload(body);
    Expect(result.status == Status::reachable, "invalid version is reachable");
    Expect(!result.has_release, "invalid version is rejected");
  }
  {
    const auto result = ParsePayload("not json");
    Expect(result.status == Status::invalid, "malformed payload is invalid");
    Expect(!result.has_release, "malformed payload has no release");
  }
  {
    const auto result = ParsePayload(R"({"platforms":{}})");
    Expect(result.status == Status::invalid, "non-array platforms are invalid");
  }

  if (failures == 0) std::printf("release_check_test passed\n");
  return failures == 0 ? 0 : 1;
}
