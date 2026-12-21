#include "screen_capturer_factory.h"

#include "screen_capturer_sck.h"

namespace steerdesk {

ScreenCapturer* ScreenCapturerFactory::Create() {
  return new ScreenCapturerSck();
}

}  // namespace steerdesk
