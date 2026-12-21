#ifndef STEERDESK_PLATFORM_AUTOSTART_BACKEND_H_
#define STEERDESK_PLATFORM_AUTOSTART_BACKEND_H_

#include <string>

namespace steerdesk::platform {

std::string GetAutostartExecutablePath();
bool EnableAutostart(const std::string& app_name,
                     const std::string& executable_path);
bool DisableAutostart(const std::string& app_name);
bool IsAutostartEnabled(const std::string& app_name);
// Upgrade existing login entries for this installation without enabling startup.
bool MigrateLegacyAutostart(const std::string& app_name);

}  // namespace steerdesk::platform

#endif  // STEERDESK_PLATFORM_AUTOSTART_BACKEND_H_
