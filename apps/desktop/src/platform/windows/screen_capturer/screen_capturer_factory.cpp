#include "screen_capturer_factory.h"

#include "screen_capturer_win.h"

namespace steerdesk {

ScreenCapturer* ScreenCapturerFactory::Create() {
  return new ScreenCapturerWin();
}

}  // namespace steerdesk
