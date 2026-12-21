#include <mutex>

#include "captured_cursor_state.h"
#include "path_manager.h"
#include "rd_log.h"
#include "screen_capturer_wgc.h"
#include "wgc_plugin_api.h"

namespace {

void InitializePluginLogger() {
  static std::once_flag once;
  std::call_once(once, []() {
    steerdesk::PathManager path_manager("SteerDesk");
    steerdesk::InitLogger(path_manager.GetLogPath(), "steerdesk-wgc");
  });
}

}  // namespace

extern "C" {

steerdesk::ScreenCapturer* SteerDeskCreateWgcCapturer() {
  return SteerDeskCreateWgcCapturerWithFrameRate(nullptr, nullptr);
}

steerdesk::ScreenCapturer* SteerDeskCreateWgcCapturerWithFrameRate(
    SteerDeskWgcReadFrameRate read_rate, const void* context) {
  InitializePluginLogger();
  return new steerdesk::ScreenCapturerWgc(read_rate, context);
}

void SteerDeskDestroyWgcCapturer(steerdesk::ScreenCapturer* capturer) {
  delete capturer;
}

int SteerDeskSetWgcCursorCapture(steerdesk::ScreenCapturer* capturer, bool enabled) {
  return static_cast<steerdesk::ScreenCapturerWgc*>(capturer)->SetCursorCapture(enabled);
}

void SteerDeskSetWgcPointerRefresh(steerdesk::ScreenCapturer* capturer, bool enabled) {
  static_cast<steerdesk::ScreenCapturerWgc*>(capturer)->SetPointerRefresh(enabled);
}

bool SteerDeskWgcFrameIsRepeat() {
  return steerdesk::current_capture_frame.repeated;
}

bool SteerDeskWgcFrameCapturesCursor() {
  return steerdesk::current_capture_frame.cursor_embedded;
}
}
