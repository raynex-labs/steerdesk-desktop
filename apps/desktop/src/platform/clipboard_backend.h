#ifndef STEERDESK_PLATFORM_CLIPBOARD_BACKEND_H_
#define STEERDESK_PLATFORM_CLIPBOARD_BACKEND_H_

namespace steerdesk::platform {

bool ClipboardMonitoring();
void HandleClipboardChange();
void RunClipboardMonitor(int check_interval_ms);
void WakeClipboardMonitor();

}  // namespace steerdesk::platform

#endif  // STEERDESK_PLATFORM_CLIPBOARD_BACKEND_H_
