/*
 * @Author: DI JUNKUN
 * @Date: 2026-04-21
 * Copyright (c) 2026 by DI JUNKUN, All Rights Reserved.
 */

#ifndef _SESSION_HELPER_SHARED_H_
#define _SESSION_HELPER_SHARED_H_

#include <Windows.h>

#include <cstdint>
#include <string>

#include "secure_desktop_cursor_state.h"

namespace steerdesk {

inline constexpr wchar_t kSteerDeskSessionHelperPipePrefix[] =
    L"\\\\.\\pipe\\SteerDeskSessionHelper-";
inline constexpr wchar_t kSteerDeskSecureInputHelperPipePrefix[] =
    L"\\\\.\\pipe\\SteerDeskSecureInputHelper-";
inline constexpr char kSteerDeskSessionHelperStatusCommand[] = "status";
inline constexpr char kSteerDeskSecureInputKeyboardCommandPrefix[] =
    "keyboard:";
inline constexpr char kSteerDeskSecureInputMouseCommandPrefix[] = "mouse:";
inline constexpr char kSteerDeskRelativeMouseCommandPrefix[] = "relative-mouse:";
// Local IPC flags following legacy mouse flags 0..8. Older helpers reject these
// instead of interpreting a high-resolution delta as a number of notches.
inline constexpr int kServicePreciseWheelVertical = 9;
inline constexpr int kServicePreciseWheelHorizontal = 10;
// IPC 9/10 predate side buttons. Keep them distinct from the wire enum.
inline constexpr int kServiceBackDown = 11;
inline constexpr int kServiceBackUp = 12;
inline constexpr int kServiceForwardDown = 13;
inline constexpr int kServiceForwardUp = 14;
inline constexpr char kSteerDeskSecureInputCaptureCommandPrefix[] = "capture:";
inline constexpr char kSteerDeskSecureInputCaptureStartCommandPrefix[] =
    "capture-start:";
inline constexpr char kSteerDeskSecureInputCaptureStopCommand[] =
    "capture-stop";
inline constexpr DWORD kSteerDeskSecureInputPipeBufferBytes = 16 * 1024 * 1024;
inline constexpr wchar_t kSteerDeskSecureDesktopFrameMappingPrefix[] =
    L"Global\\SteerDeskSecureDesktopFrame-";
inline constexpr wchar_t kSteerDeskSecureDesktopFrameReadyEventPrefix[] =
    L"Global\\SteerDeskSecureDesktopFrameReady-";
inline constexpr uint32_t kSteerDeskSecureDesktopFrameMagic = 0x50444358;
// Version 3 distinguishes embedded, hidden and unavailable cursor states.
// The GUI and local session helper must be deployed together.
inline constexpr uint32_t kSteerDeskSecureDesktopFrameVersion = 3;

#pragma pack(push, 1)
struct SteerDeskSecureDesktopFrameHeader {
  uint32_t magic;
  uint32_t version;
  int32_t left;
  int32_t top;
  uint32_t width;
  uint32_t height;
  uint32_t payload_size;
  SecureDesktopCursorSnapshot cursor;
};

struct SteerDeskSecureDesktopSharedFrameHeader {
  uint32_t magic;
  uint32_t version;
  volatile uint32_t writing;
  uint32_t sequence;
  int32_t left;
  int32_t top;
  uint32_t width;
  uint32_t height;
  uint32_t payload_size;
  uint32_t buffer_size;
  SecureDesktopCursorSnapshot cursor;
};
#pragma pack(pop)

inline std::wstring GetSteerDeskSessionHelperPipeName(DWORD session_id) {
  return std::wstring(kSteerDeskSessionHelperPipePrefix) +
         std::to_wstring(session_id);
}

inline std::wstring GetSteerDeskSecureInputHelperPipeName(DWORD session_id) {
  return std::wstring(kSteerDeskSecureInputHelperPipePrefix) +
         std::to_wstring(session_id);
}

inline std::wstring GetSteerDeskSecureDesktopFrameMappingName(
    DWORD session_id) {
  return std::wstring(kSteerDeskSecureDesktopFrameMappingPrefix) +
         std::to_wstring(session_id);
}

inline std::wstring GetSteerDeskSecureDesktopFrameReadyEventName(
    DWORD session_id) {
  return std::wstring(kSteerDeskSecureDesktopFrameReadyEventPrefix) +
         std::to_wstring(session_id);
}

}  // namespace steerdesk

#endif
