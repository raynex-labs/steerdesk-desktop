#include <Windows.h>

#include <iostream>
#include <nlohmann/json.hpp>
#include <string>

#include "path_manager.h"
#include "platform/single_instance.h"
#include "platform/windows/autostart_task.h"
#include "platform/windows/executable_path.h"
#include "rd_log.h"
#include "service_host.h"
#include "unattended_config.h"

namespace {

void PrintUsage() {
  std::cout
      << "SteerDesk Windows service skeleton\n"
      << "  --service    Run under the Windows Service Control Manager\n"
      << "  --console    Run the service loop in console mode\n"
      << "  --install    Install the service for the current executable\n"
      << "  --uninstall  Remove the installed service\n"
      << "  --autostart-uninstall  Remove login entries for the sibling SteerDesk.exe\n"
      << "  --purge-local-data     Delete SteerDesk data after service removal\n"
      << "  --start      Start the installed service\n"
      << "  --stop       Stop the installed service\n"
      << "  --sas        Ask the service to send Secure Attention Sequence\n"
      << "  --ping       Ping the running service over named pipe IPC\n"
      << "  --status     Query runtime status over named pipe IPC\n"
      << "  --build-id   Print the build used by this executable\n"
      << "  --verify-repair [build-id]   Check the service and any enabled unattended host\n"
      << "  --verify-upgrade [build-id]  Check the registered service and live unattended host\n";
}

std::string ServiceVerificationError(const std::string& expected, bool repair) {
  const auto executable = steerdesk::platform::CurrentExecutablePath();
  DWORD start_type = SERVICE_DEMAND_START;
  if (expected != steerdesk::WindowsHostBuildId())
    return "The installed service binary differs from the package.";
  if (steerdesk::QuerySteerDeskServiceRegistration(executable, nullptr, &start_type) !=
      steerdesk::ServiceRegistrationState::current)
    return "The service registration does not match this installation.";
  bool unattended = false;
  if (!steerdesk::QueryUnattendedEnabled(unattended))
    return "Cannot read the unattended boot startup setting.";
  // A manual service is valid for an interactive installation. Upgrades
  // must still prove that the previously enabled host came back online.
  const bool service_only = repair && !unattended && start_type == SERVICE_DEMAND_START;
  if (!service_only && (start_type != SERVICE_AUTO_START || !unattended))
    return "Unattended boot startup is not enabled for this installation.";
  // Allow the same initial device/capture startup window as the host watchdog.
  // A local heartbeat is enough, including on an offline or LAN-only machine.
  const auto deadline = GetTickCount64() + 120000;
  bool service_replied = false;
  do {
    const auto reply = nlohmann::json::parse(
        steerdesk::QuerySteerDeskService("runtime-builds", 1000), nullptr, false);
    if (reply.is_object()) {
      if (reply.value("error", nlohmann::json{}) == "unknown_command")
        return "The running service predates upgrade verification.";
      const auto service = reply.find("service");
      if (service != reply.end()) {
        if (*service != expected) return "Unexpected running service build: " + service->dump();
        if (reply.value("registered_binary", nlohmann::json{}) != true)
          return "The running service belongs to a different or unavailable installation path.";
        if (service_only) return {};
        service_replied = true;
        const auto host = reply.find("host");
        if (host != reply.end() && host->is_string() && *host != "") {
          if (*host == expected) return {};
          return "Unexpected running unattended host build: " + host->dump();
        }
      }
    }
    Sleep(500);
  } while (GetTickCount64() < deadline);
  return service_replied ? "Timed out waiting for the current host's build heartbeat."
                         : "Timed out waiting for the running service's build response.";
}

}  // namespace

int main(int argc, char* argv[]) {
  if (argc <= 1) {
    PrintUsage();
    return 0;
  }

  std::string command = argv[1];
  if (command == "--build-id" && argc == 2) {
    std::cout << steerdesk::WindowsHostBuildId() << '\n';
    return 0;
  }
  if ((command == "--verify-upgrade" || command == "--verify-repair") &&
      (argc == 2 || argc == 3)) {
    const bool repair = command == "--verify-repair";
    const auto expected = argc == 3 ? std::string(argv[2]) : steerdesk::WindowsHostBuildId();
    const auto error = ServiceVerificationError(expected, repair);
    if (!error.empty()) {
      steerdesk::PathManager paths("SteerDesk");
      steerdesk::InitLogger(paths.GetLogPath(), "steerdesk-service-cli");
      steerdesk::get_logger()->error("Service {} incomplete: {} Expected build: {}",
                                     repair ? "repair" : "upgrade", error, expected);
      std::cerr << error << '\n';
      return 1;
    }
    std::cout << (repair ? "Service repair verified: " : "Service and unattended host verified: ")
              << expected << '\n';
    return 0;
  }
  if (command == "--install") {
    return steerdesk::RunServiceInstallCommand(steerdesk::platform::CurrentExecutablePath());
  }
  // The uninstaller must work without loading SteerDesk.exe or its UI runtime.
  // Purge before constructing the host, which initializes the service log.
  if (command == "--purge-local-data" && argc == 2) {
    return steerdesk::RunServicePurgeCommand(/*include_app_data=*/true);
  }
  if (command == "--stop" || command == "--start" || command == "--uninstall" ||
      (command == "--autostart-uninstall" && argc == 2)) {
    steerdesk::platform::SingleInstanceGuard command_guard;
    std::string error;
    if (command_guard.TryAcquire(steerdesk::platform::InstanceRole::kServiceCli, error) !=
        steerdesk::platform::InstanceResult::kAcquired) {
      std::cerr << (error.empty() ? "Another service command is running" : error) << '\n';
      return 1;
    }
    steerdesk::PathManager paths("SteerDesk");
    if (command == "--autostart-uninstall") {
      steerdesk::InitLogger(paths.GetLogPath(), "steerdesk-autostart-cli");
      const auto gui = steerdesk::platform::SiblingExecutablePath(L"SteerDesk.exe");
      return steerdesk::platform::RemoveInstalledAutostart("SteerDesk", gui.wstring()) ? 0 : 1;
    }
    steerdesk::InitLogger(paths.GetLogPath(), "steerdesk-service-cli");
    bool success = false;
    if (command == "--stop") success = steerdesk::StopSteerDeskService();
    if (command == "--start") success = steerdesk::StartSteerDeskService();
    if (command == "--uninstall") success = steerdesk::UninstallSteerDeskService();
    std::cout << command.substr(2) << (success ? " ok" : " failed") << '\n';
    return success ? 0 : 1;
  }
  steerdesk::SteerDeskServiceHost host;
  if (command == "--service") {
    return host.RunAsService();
  }
  if (command == "--console") {
    return host.RunInConsole();
  }
  if (command == "--sas") {
    std::cout << steerdesk::QuerySteerDeskService("sas") << std::endl;
    return 0;
  }
  if (command == "--ping") {
    std::cout << steerdesk::QuerySteerDeskService("ping") << std::endl;
    return 0;
  }
  if (command == "--status") {
    std::cout << steerdesk::QuerySteerDeskService("status") << std::endl;
    return 0;
  }

  PrintUsage();
  return 1;
}
