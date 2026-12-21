#ifndef STEERDESK_COMMON_WINDOWS_INPUT_MARKER_H_
#define STEERDESK_COMMON_WINDOWS_INPUT_MARKER_H_

#include <cstdint>

namespace steerdesk {

// SendInput copies dwExtraInfo into KBDLLHOOKSTRUCT. Tag SteerDesk-generated
// keyboard input so the controller hook can ignore only its own injections
// while still accepting input from accessibility tools or remote sessions.
inline constexpr std::uintptr_t kInjectedKeyboardInputMarker = 0x4353444B;
inline constexpr std::uintptr_t kInjectedMouseInputMarker = 0x4353444D;

}  // namespace steerdesk

#endif  // STEERDESK_COMMON_WINDOWS_INPUT_MARKER_H_
