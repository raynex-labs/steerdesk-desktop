#include "steerdesk_ui.h"
#include "application/window_presentation.h"
#include "slint_render_test_platform.h"
#include "fa_solid_900.h"
#include "features/gallery/gallery_window_state.h"
#include "ui/ui_localization.h"

#include <slint-platform.h>

#include <algorithm>
#include <cassert>
#include <charconv>
#include <chrono>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <memory>
#include <string>
#include <string_view>
#include <thread>
#include <vector>

namespace {

// Set the STEERDESK_*_UI_SNAPSHOT variables while using Slint's software
// renderer to export deterministic active and inactive visual-check images.
bool WriteWindowSnapshot(const slint::Window &window, const char *path) {
  const auto snapshot = window.take_snapshot();
  if (!snapshot) {
    return false;
  }

  std::ofstream output(path, std::ios::binary);
  output << "P6\n"
         << snapshot->width() << ' ' << snapshot->height() << "\n255\n";
  for (const auto &pixel : *snapshot) {
    output.put(static_cast<char>(pixel.r));
    output.put(static_cast<char>(pixel.g));
    output.put(static_cast<char>(pixel.b));
  }
  return output.good();
}

bool RegisterFontAwesome(slint::Window &window) {
  return !window.window_handle()
              .register_font_from_data(fa_solid_900_ttf,
                                       fa_solid_900_ttf_len)
              .has_value();
}

struct CaptureOptions {
  bool enabled = false;
  std::string page;
  int language = 0;
  std::string snapshot_path;
  std::string demo_assets_path;
};

// Compatibility entry point for the former application-level debug capture
// mode. STEERDESK_UI_CAPTURE keeps the interactive workflow, while
// STEERDESK_UI_CAPTURE_SNAPSHOT writes a deterministic PPM and exits so every
// page can be exercised in automation. The legacy /tmp overrides still win.
std::string ReadFirstLine(const char *path) {
  std::ifstream input(path);
  std::string value;
  std::getline(input, value);
  return value;
}

CaptureOptions LoadCaptureOptions() {
  CaptureOptions options;
  if (const char *capture = std::getenv("STEERDESK_UI_CAPTURE")) {
    options.enabled = std::string_view(capture) != "0";
  }
  if (!options.enabled) {
    return options;
  }

  if (const char *page = std::getenv("STEERDESK_UI_CAPTURE_PAGE")) {
    options.page = page;
  }
  if (const std::string page_override =
          ReadFirstLine("/tmp/steerdesk-ui-capture-page");
      !page_override.empty()) {
    options.page = page_override;
  }

  std::string language_value =
      ReadFirstLine("/tmp/steerdesk-ui-capture-language");
  if (language_value.empty()) {
    if (const char *language =
            std::getenv("STEERDESK_UI_CAPTURE_LANGUAGE")) {
      language_value = language;
    }
  }
  if (!language_value.empty()) {
    int language = 0;
    const auto [end, error] = std::from_chars(
        language_value.data(), language_value.data() + language_value.size(),
        language);
    if (error == std::errc{} &&
        end == language_value.data() + language_value.size()) {
      options.language =
          steerdesk::localization::detail::ClampLanguageIndex(language);
    }
  }
  if (const char *snapshot =
          std::getenv("STEERDESK_UI_CAPTURE_SNAPSHOT")) {
    options.snapshot_path = snapshot;
  }
  if (const char *assets = std::getenv("STEERDESK_UI_CAPTURE_DEMO_ASSETS")) {
    options.demo_assets_path = assets;
  }
  return options;
}

// Opt-in documentation data, separate from the smoke test's baseline state.
// The images are public page captures, never a user's cached remote desktops.
bool ConfigureDocumentationDemo(
    const slint::ComponentHandle<steerdesk::ui::MainWindow> &window,
    const CaptureOptions &options) {
  if (options.demo_assets_path.empty()) {
    return true;
  }
  struct DemoDevice {
    const char *id;
    const char *name;
    const char *thumbnail;
  };
  const DemoDevice devices[] = {
      {"987654321", "Dev Workstation", "fixtures/source.png"},
      {"246813579", "Office PC", "fixtures/website.png"},
      {"135792468", "Home Laptop", "web-client.png"},
      {"864209753", "Studio Mac", "fixtures/source.png"},
      {"753198642", "Build Server", "fixtures/website.png"},
      {"642087531", "Test Device", "web-client.png"},
  };
  std::vector<steerdesk::ui::RecentConnection> connections;
  for (const auto &device : devices) {
    if (connections.size() == 3 && options.page != "main-recent-overflow" &&
        options.page != "main-recent-scrolled") {
      break;
    }
    const std::string path = options.demo_assets_path + "/" + device.thumbnail;
    const auto thumbnail =
        slint::Image::load_from_path(slint::SharedString(path.c_str()));
    if (thumbnail.size().width == 0 || thumbnail.size().height == 0) {
      std::cerr << "Missing documentation thumbnail: " << path << '\n';
      return false;
    }
    steerdesk::ui::RecentConnection connection{};
    connection.remote_id = device.id;
    connection.display_name = device.name;
    connection.host_name = device.name;
    connection.online = true;
    connection.thumbnail = thumbnail;
    connection.has_thumbnail = true;
    connections.emplace_back(std::move(connection));
  }
  window->set_recent_connections(
      std::make_shared<slint::VectorModel<steerdesk::ui::RecentConnection>>(
          std::move(connections)));
  window->set_signal_connected(true);
#if defined(_WIN32) || defined(__APPLE__) || defined(__linux__)
  window->set_privacy_setting_available(true);
#endif
  if (options.page == "about") {
    window->set_current_version("v1.5.2");
  }
  return true;
}

bool IsRedesignCapturePage(const std::string &page) {
  return page == "start" || page == "settings" || page == "recent" || page.starts_with("devices") ||
         page == "device-detail" || page.starts_with("wall") ||
         page.starts_with("group");
}

// Two-level navigation, device library, monitor wall and group control.
bool ConfigureRedesignDemo(
    const slint::ComponentHandle<steerdesk::ui::MainWindow> &window,
    const CaptureOptions &options) {
  struct DemoDevice {
    const char *id;
    const char *name;
    const char *platform;
    const char *group;
    bool online;
  };
  const DemoDevice devices[] = {
      {"987654321", "Dev Workstation", "windows", "工作室", true},
      {"246813579", "Office PC", "windows", "办公室", true},
      {"135792468", "Home Laptop", "macos", "个人", true},
      {"864209753", "Studio Mac", "macos", "工作室", false},
      {"753198642", "Build Server", "linux", "办公室", true},
      {"642087531", "Pixel Fold", "android", "个人", false},
  };
  std::vector<steerdesk::ui::DeviceEntry> entries;
  std::vector<steerdesk::ui::GalleryTile> tiles;
  for (const auto &device : devices) {
    steerdesk::ui::DeviceEntry entry{};
    entry.id = device.id;
    entry.name = device.name;
    entry.name = device.name;
    entry.endpoint = device.id;
    entry.group_names = device.group;
    entry.platform = device.platform;
    entry.connected = device.online;
    entry.online = device.online;
    entry.presence_known = true;
    entry.status = device.online ? "在线" : "离线";

    steerdesk::ui::GalleryTile tile{};
    tile.id = device.id;
    tile.name = device.name;
    tile.online = tile.presence_known = tile.connected = device.online;
    tiles.push_back(tile);
    entries.push_back(std::move(entry));
  }
  slint::Image thumbnail;
  if (!options.demo_assets_path.empty()) {
    thumbnail = slint::Image::load_from_path(slint::SharedString(
        (options.demo_assets_path + "/fixtures/source.png").c_str()));
    if (thumbnail.size().width == 0 || thumbnail.size().height == 0) {
      return false;
    }
  }
  for (auto &tile : tiles) {
    tile.connected = false;
    tile.online = false;
    tile.status = "离线";
    tile.presence_known = true;
  }

  const std::string &page = options.page;
  std::vector<steerdesk::ui::DeviceEntry> wall_entries;
  const bool wall_page =
      page == "wall" || page == "wall-select" || page == "wall-batch";
  const bool group_page = page == "group" || page == "group-confirm";
  auto model = std::make_shared<slint::VectorModel<steerdesk::ui::DeviceEntry>>();
  for (const auto& entry : entries) model->push_back(entry);
  window->set_device_entries(model);
  if (page.starts_with("devices")) {
    window->set_active_page(2);
    window->set_gallery_groups(
        std::make_shared<slint::VectorModel<slint::SharedString>>(
            std::vector{slint::SharedString("全部"), slint::SharedString("工作室"),
                        slint::SharedString("办公室"), slint::SharedString("个人")}));
    window->set_gallery_count(static_cast<int>(entries.size()));
    window->set_gallery_connected(4);
    window->set_gallery_total_count(static_cast<int>(entries.size()));
    window->set_gallery_total_connected(4);
    window->set_gallery_total_online(4);
    window->set_gallery_group_counts(std::make_shared<slint::VectorModel<int>>(
        std::vector{6, 2, 2, 2}));
    window->set_gallery_manage_groups(
        std::make_shared<slint::VectorModel<slint::SharedString>>(
            std::vector{slint::SharedString("工作室"), slint::SharedString("办公室"),
                        slint::SharedString("个人")}));
    if (page == "devices-groups") window->set_group_manager_open(true);
    if (page == "devices-add") window->set_gallery_adding(true);
    if (page == "devices-import") window->set_gallery_importing(true);
  } else if (page == "device-detail") {
    window->set_active_device_id(entries.front().id);
    window->set_gallery_focused(tiles.front());
    window->set_active_page(3);
    window->set_gallery_tiles(
        std::make_shared<slint::VectorModel<steerdesk::ui::GalleryTile>>(
            std::vector{tiles.front()}));
    window->set_gallery_count(6);
    window->set_gallery_connected(4);
  } else if (page == "recent") {
    std::vector<steerdesk::ui::RecentConnection> recent;
    for (size_t index = 0; index < entries.size(); ++index) {
      steerdesk::ui::RecentConnection connection{};
      connection.remote_id = entries[index].id;
      connection.display_name = entries[index].name;
      connection.endpoint = entries[index].endpoint;
      connection.online = entries[index].online;
      connection.connected = index == 2;
      connection.platform = entries[index].platform;
      connection.group_names = entries[index].group_names;
      recent.push_back(connection);
    }
    window->set_recent_connections(
        std::make_shared<slint::VectorModel<steerdesk::ui::RecentConnection>>(
            recent));
    window->set_active_page(1);
    window->set_gallery_tiles(
        std::make_shared<slint::VectorModel<steerdesk::ui::GalleryTile>>(tiles));
  } else if (wall_page) {
    window->set_active_page(2);
    window->set_gallery_groups(std::make_shared<slint::VectorModel<slint::SharedString>>(std::vector{slint::SharedString("全部")}));
    std::vector<steerdesk::ui::GalleryTile> wall_tiles;
    wall_entries = entries;
    const size_t count = page == "wall" ? 4 : entries.size();
    for (size_t index = 0; index < count; ++index) {
      auto tile = tiles[index];
      tile.selected = page == "wall-batch";
      wall_tiles.push_back(tile);
      wall_entries[index].selected = true;
      wall_entries[index].status = tile.online ? "在线" : "离线";
    }
    window->set_device_entries(
        std::make_shared<slint::VectorModel<steerdesk::ui::DeviceEntry>>(
            wall_entries));
    window->set_gallery_tiles(
        std::make_shared<slint::VectorModel<steerdesk::ui::GalleryTile>>(
            wall_tiles));
    window->set_gallery_count(static_cast<int>(wall_tiles.size()));
    window->set_gallery_connected(static_cast<int>(wall_tiles.size()));
    window->set_wall_selected_count(static_cast<int>(wall_tiles.size()));
    if (page == "wall") {
        window->set_monitor_wall_open(true);
      window->set_gallery_batch(false);
    } else if (page == "wall-batch") {
      window->set_monitor_wall_open(true);
      window->set_gallery_batch(true);
      window->set_gallery_selected(static_cast<int>(wall_tiles.size()));
    } else {
      window->set_wall_select_open(true);
    }
  } else if (group_page) {
    window->set_gallery_tiles(
        std::make_shared<slint::VectorModel<steerdesk::ui::GalleryTile>>(tiles));
    window->set_gallery_count(6);
    window->set_gallery_connected(4);
    window->set_gallery_controlling(true);
    window->set_active_page(3);
    window->set_active_device_id(entries.front().id);
    window->set_gallery_focused(tiles.front());
    if (page == "group") {
      window->set_group_master_id(entries.front().id);
      window->set_group_control_open(true);
    } else {
      window->set_group_master_id(entries.front().id);
      window->set_group_master_name(entries.front().name);
      window->set_group_master_platform(entries.front().platform);
      window->set_group_peer_count(3);
      window->set_group_confirm_open(true);
    }
  }
  return true;
}

bool HasNonEmptyEnvironmentVariable(const char *name) {
  const char *value = std::getenv(name);
  return value != nullptr && value[0] != '\0';
}

void ResetMainCaptureState(
    const slint::ComponentHandle<steerdesk::ui::MainWindow> &window) {
  window->set_settings_open(false);
  window->set_self_host_settings_open(false);
  window->set_about_open(false);
  window->set_reset_password_open(false);
  window->set_reset_password_invalid(false);
  window->set_new_password_input("");
  window->set_alias_open(false);
  window->set_alias_input("");
  window->set_rename_group_open(false);
  window->set_rename_group_target("");
  window->set_rename_group_input("");
  window->set_rename_group_error("");
  window->set_delete_open(false);
  window->set_offline_warning("");
  window->set_connection_dialog_open(false);
  window->set_connection_status_text("");
  window->set_connection_pending(false);
  window->set_connection_password_required(false);
  window->set_connection_validating(false);
  window->set_permission_dialog_open(false);
  window->set_screen_recording_granted(true);
  window->set_accessibility_granted(true);
  window->set_wayland_notice_open(false);
  window->set_settings_session_active(false);
  window->set_portable_service_settings_visible(false);
  window->set_portable_service_dialog_open(false);
  window->set_portable_service_suppressed_notice_open(false);
}

void ConfigureMainCapturePage(
    const slint::ComponentHandle<steerdesk::ui::MainWindow> &window,
    const CaptureOptions &options) {
  const int language = steerdesk::ui_localization::ApplyMainWindowStrings(
      window, options.language);
  steerdesk::ui_localization::ApplyStreamWindowStrings(window, language);
  window->set_language_index(language);
  ResetMainCaptureState(window);

#if _WIN32
  window->set_custom_titlebar(false);
#if STEERDESK_PORTABLE
  window->set_portable_service_settings_visible(true);
#endif
#elif defined(__linux__)
  window->set_custom_titlebar(HasNonEmptyEnvironmentVariable("DISPLAY"));
#else
  window->set_custom_titlebar(false);
#endif

  if (options.page == "settings" || options.page == "settings-scroll-hover" ||
      options.page == "settings-scrolled" || options.page == "settings-scroll-drag") {
    window->set_settings_open(true);
  } else if (options.page == "main-menu-badges") {
    window->set_announcement_unread(4);
  } else if (options.page == "settings-deskhub" ||
             options.page == "settings-deskhub-error") {
    window->set_settings_open(true);
    window->set_settings_tab(1);
    if (options.page == "settings-deskhub-error") {
      window->set_gallery_settings_error(
          window->global<steerdesk::ui::GalleryStrings>().invoke_tr(
              "无法保存设置，请重试。", "Unable to save settings. Please try again.",
              "Не удалось сохранить настройки. Повторите попытку."));
    }
  } else if (options.page == "self-hosted") {
    window->set_settings_open(true);
    window->set_self_host_settings_open(true);
  } else if (options.page == "about" || options.page == "about-checking" ||
             options.page == "about-failed" || options.page == "about-update") {
    window->set_current_version("v1.3.5-1-20260924");
    window->set_about_open(true);
  } else if (options.page == "update" || options.page == "update-checking" ||
             options.page == "update-failed" || options.page == "update-unavailable") {
    window->set_current_version("v1.0.0");
    window->set_update_open(true);
    if (options.page == "update") {
      window->set_update_available(true);
      window->set_update_required(true);
      window->set_update_latest_version("v1.1.0");
      window->set_update_notes(
          "修复远程会话恢复失败后无法重新加入的问题。\n"
          "改进高分屏与多显示器下的画面清晰度。\n"
          "新增鼠标滚轮灵敏度调节。");
      window->set_update_has_download(true);
    } else if (options.page == "update-checking") {
      window->set_update_checking(true);
    } else if (options.page == "update-failed") {
      window->set_update_failed(true);
    } else {
      window->set_update_unavailable(true);
    }
  } else if (options.page == "reset-password") {
    window->set_reset_password_open(true);
  } else if (options.page == "reset-password-invalid") {
    window->set_reset_password_open(true);
    window->set_reset_password_invalid(true);
    window->set_new_password_input("123");
  } else if (options.page == "alias") {
    window->set_alias_input("Office workstation");
    window->set_alias_open(true);
  } else if (options.page == "delete") {
    window->set_delete_open(true);
  } else if (options.page == "offline") {
    window->set_offline_warning(steerdesk::ui_localization::Text(
        steerdesk::localization::device_offline[language]));
  } else if (options.page == "connection") {
    window->set_connection_status_text(steerdesk::ui_localization::Text(
        steerdesk::localization::p2p_connecting[language]));
    window->set_connection_pending(true);
    window->set_connection_dialog_open(true);
  } else if (options.page == "connection-password") {
    window->set_connection_status_text(steerdesk::ui_localization::Text(
        steerdesk::localization::reinput_password[language]));
    window->set_connection_password_required(true);
    window->set_connection_dialog_open(true);
  } else if (options.page == "service") {
    window->set_portable_service_settings_visible(true);
    window->set_portable_service_dialog_open(true);
  } else if (options.page == "service-notice") {
    window->set_portable_service_settings_visible(true);
    window->set_portable_service_suppressed_notice_open(true);
  } else if (options.page == "permission") {
    window->set_permission_dialog_open(true);
    window->set_screen_recording_granted(false);
    window->set_accessibility_granted(false);
  } else if (options.page == "wayland-notice") {
    window->set_wayland_notice_open(true);
  }
}

slint::Image CreateStreamPreviewImage() {
  constexpr int preview_width = 640;
  constexpr int preview_height = 360;
  slint::SharedPixelBuffer<slint::Rgb8Pixel> pixels(preview_width,
                                                    preview_height);
  auto *data = reinterpret_cast<uint8_t *>(pixels.begin());
  for (int y = 0; y < preview_height; ++y) {
    for (int x = 0; x < preview_width; ++x) {
      const bool border = x < 8 || y < 8 || x >= preview_width - 8 ||
                          y >= preview_height - 8;
      const size_t offset = (static_cast<size_t>(y) * preview_width + x) * 3;
      data[offset] =
          border ? 240 : static_cast<uint8_t>(35 + 150 * x / preview_width);
      data[offset + 1] =
          border ? 70 : static_cast<uint8_t>(35 + 150 * y / preview_height);
      data[offset + 2] = border ? 70 : 90;
    }
  }
  return slint::Image(std::move(pixels));
}

void ConfigureStreamCapturePage(
    const slint::ComponentHandle<steerdesk::ui::StreamWindow> &stream,
    int language) {
  language = steerdesk::ui_localization::ApplyStreamWindowStrings(
      stream, language);
  stream->set_native_video_enabled(false);
  stream->set_window_maximized(false);
  stream->set_fullscreen_enabled(false);
  stream->set_stats_visible(false);
  stream->set_file_transfer_visible(false);
  stream->set_receiving_text("");
  stream->set_status_text("");

  stream->set_session_title("Mac (589173341)");
  stream->set_displays(
      std::make_shared<slint::VectorModel<slint::SharedString>>(
          std::vector{slint::SharedString("Display 1")}));
  stream->set_frame(CreateStreamPreviewImage());
  stream->set_has_frame(true);
  const float height = stream->get_custom_titlebar() ? 752.0f : 720.0f;
  stream->window().set_size(
      slint::LogicalSize(slint::Size<float>{1280.0f, height}));
}

void ConfigureServerCapturePage(
    const slint::ComponentHandle<steerdesk::ui::ServerWindow> &server,
    int language) {
  language = steerdesk::localization::detail::ClampLanguageIndex(language);
  steerdesk::ui::ControllerEntry controller;
  controller.remote_id = "589173341";
  controller.display_name = "Mac";
  server->set_controllers(
      std::make_shared<slint::VectorModel<steerdesk::ui::ControllerEntry>>(
          std::vector{controller}));
  steerdesk::ui_localization::ApplyServerStrings(server, language);
  server->set_file_transfer_visible(false);
  server->set_sending_file(false);
  server->window().set_size(slint::LogicalSize(
      slint::Size<float>{225.0f, server->get_content_height()}));
}

int RunCaptureMode(
    const CaptureOptions &options,
    slint::ComponentHandle<steerdesk::ui::MainWindow> &window,
    slint::ComponentHandle<steerdesk::ui::StreamWindow> &stream,
    slint::ComponentHandle<steerdesk::ui::ServerWindow> &server) {
  window->on_format_remote_id([](slint::SharedString id) { return id; });
  ConfigureMainCapturePage(window, options);
  if (!ConfigureDocumentationDemo(window, options)) {
    return 8;
  }
  if (options.page.starts_with("devices") || options.page == "wall" ||
      options.page == "wall-select" || options.page == "wall-batch" ||
      options.page == "group" || options.page == "group-confirm" ||
      options.page == "device-detail") {
      if (!ConfigureRedesignDemo(window, options)) {
      return 8;
    }
    }
  // Preview DeskHub with the same demo images, without opening any sessions.
  if (options.page.starts_with("gallery")) {
    window->set_active_page(1);
    std::vector<steerdesk::ui::GalleryTile> tiles;
    const auto recent = window->get_recent_connections();
    for (size_t index = 0; index < recent->row_count(); ++index) {
      const auto device = recent->row_data(index).value();
      steerdesk::ui::GalleryTile tile{};
      tile.id = device.remote_id;
      tile.name = device.display_name;
      tile.online = tile.presence_known = tile.connected = true;
      tile.has_frame = device.has_thumbnail;
      tile.frame = device.thumbnail;
      tile.selected = options.page == "gallery-batch";
      tiles.push_back(tile);
    }
    window->set_gallery_tiles(
        std::make_shared<slint::VectorModel<steerdesk::ui::GalleryTile>>(tiles));
    window->set_gallery_count(static_cast<int>(tiles.size()));
    window->set_gallery_connected(static_cast<int>(tiles.size()));
    window->set_gallery_groups(
        std::make_shared<slint::VectorModel<slint::SharedString>>(
            std::vector{window->global<steerdesk::ui::GalleryStrings>().invoke_tr(
                "全部设备", "All devices", "Все устройства")}));
    window->set_gallery_batch(options.page == "gallery-batch");
    window->set_gallery_selected(options.page == "gallery-batch"
                                    ? static_cast<int>(tiles.size()) : 0);
    window->set_gallery_adding(options.page == "gallery-add");
    if (options.page == "gallery-focus" && !tiles.empty())
      window->set_gallery_focused(tiles.front());
    // Match the initial 960 x 720 DeskHub window including its frame.
    auto size = slint::LogicalSize(slint::Size<float>{960.0f, 720.0f});
#if defined(_WIN32)
    size = steerdesk::WindowsGalleryClientSize(window->window(), size);
#elif defined(__APPLE__)
    size.height -= 22.0f;
#endif
    window->window().set_size(size);
  }
  // Workbench states use the same rendered components and demo-only data.
  if (options.page == "main-empty" || options.page == "main-empty-group") {
    window->set_recent_connections(
        std::make_shared<slint::VectorModel<steerdesk::ui::RecentConnection>>());
    window->set_recent_group_index(options.page == "main-empty-group" ? 1 : 0);
  } else if (options.page == "main-error") {
    window->set_remote_id_input("123");
    window->set_connection_input_error(
        window->global<steerdesk::ui::GalleryStrings>().invoke_tr(
            "请输入完整的 9 位设备 ID", "Enter a complete 9-digit device ID",
            "Введите полный ID устройства из 9 цифр"));
  } else if (options.page == "main-offline") {
    window->set_signal_connected(false);
    window->set_password_visible(false);
    const auto connections = window->get_recent_connections();
    for (size_t index = 0; index < connections->row_count(); ++index) {
      auto device = connections->row_data(index).value();
      device.online = false;
      connections->set_row_data(index, device);
    }
  }
  stream->hide();
  server->hide();

  slint::Window *capture_window = &window->window();
  const bool capture_stream =
      options.page == "stream" || options.page == "stream-video-settings";
  if (capture_stream) {
    stream->set_custom_titlebar(window->get_custom_titlebar());
    ConfigureStreamCapturePage(stream, options.language);
    if (!options.demo_assets_path.empty()) {
      // Reuse a public page capture as an explicitly illustrative remote frame.
      const auto frame = slint::Image::load_from_path(slint::SharedString(
          (options.demo_assets_path + "/fixtures/website.png").c_str()));
      if (frame.size().width == 0 || frame.size().height == 0) {
        return 8;
      }
      stream->set_frame(frame);
      stream->set_session_title("Office PC (246813579)");
      stream->set_privacy_can_toggle(true);
      stream->set_privacy_off(true);
      stream->window().set_size(
          slint::LogicalSize(slint::Size<float>{960.0f, 600.0f}));
    }
    if (options.page == "stream-video-settings") {
      stream->set_video_settings_enabled(true);
      stream->set_video_menu_open(true);
    }
    window->hide();
    stream->show();
    capture_window = &stream->window();
  } else if (options.page == "server") {
    ConfigureServerCapturePage(server, options.language);
    window->hide();
    server->show();
    capture_window = &server->window();
  } else {
    window->show();
  }

  std::cerr << "SNAP path='" << options.snapshot_path << "' page=" << options.page << "\n";
  if (!options.snapshot_path.empty()) {
    // Let the native backend apply its window size and display scale before
    // taking the snapshot; capturing immediately after show() can yield 1x.
    bool snapshot_written = false;
    slint::Timer snapshot_timer;
    slint::Timer capture_settle_timer;
    slint::Timer pointer_move_timer;
    snapshot_timer.start(slint::TimerMode::SingleShot,
                         std::chrono::milliseconds(250), [&] {
      if (options.page == "main-device-tooltip" ||
          options.page == "main-device-tooltip-moved" ||
          options.page == "main-device-tooltip-edge" ||
          options.page == "main-device-tooltip-exit") {
        const float titlebar = window->get_minimum_window_height() - 472.0f;
        window->window().dispatch_pointer_move_event(
            slint::LogicalPosition(slint::Point<float>{90.0f, titlebar + 330.0f}));
        if (options.page != "main-device-tooltip") {
          // A second event in the same card verifies hover movement without
          // pressing the mouse or relying on another enter/leave event.
          pointer_move_timer.start(slint::TimerMode::SingleShot,
                                   std::chrono::milliseconds(50), [&, titlebar] {
            const bool edge = options.page == "main-device-tooltip-edge";
            const bool leave = options.page == "main-device-tooltip-exit";
            window->window().dispatch_pointer_move_event(slint::LogicalPosition(
                slint::Point<float>{leave ? 2.0f : edge ? window->get_minimum_window_width() - 40.0f : 170.0f,
                    leave ? 2.0f : titlebar + 340.0f}));
          });
        }
      } else if (options.page == "settings-scroll-hover" ||
                 options.page == "settings-scrolled" ||
                 options.page == "settings-scroll-drag") {
        const float window_width = window->get_minimum_window_width();
        const float window_height = window->get_minimum_window_height();
        const float sidebar_width = window_width < 880.0f ? 64.0f : 208.0f;
        const float content_width = window_width - sidebar_width;
        const float page_width = std::min(860.0f, content_width - 48.0f);
        const float page_x = sidebar_width + (content_width - page_width) / 2.0f;
        const auto scrollbar_position = slint::LogicalPosition(
            slint::Point<float>{page_x + page_width - 7.0f, 148.0f});
        if (options.page == "settings-scrolled") {
          window->window().dispatch_pointer_scroll_event(
              slint::LogicalPosition(slint::Point<float>{page_x + page_width / 2.0f, 200.0f}),
              0.0f, -2000.0f);
        }
        window->window().dispatch_pointer_move_event(scrollbar_position);
        if (options.page == "settings-scroll-drag") {
          window->window().dispatch_pointer_press_event(
              scrollbar_position, slint::PointerEventButton::Left);
          const auto drag_end = slint::LogicalPosition(
              slint::Point<float>{page_x + page_width - 7.0f,
                  std::min(window_height - 80.0f, 320.0f)});
          window->window().dispatch_pointer_move_event(drag_end);
          window->window().dispatch_pointer_release_event(
              drag_end, slint::PointerEventButton::Left);
        }
      } else if (options.page == "main-recent-scrolled") {
        window->window().dispatch_pointer_scroll_event(
            slint::LogicalPosition(slint::Point<float>{
                400.0f, window->get_minimum_window_height() - 472.0f + 360.0f}),
            -400.0f, 0.0f);
        window->window().dispatch_pointer_move_event(
            slint::LogicalPosition(slint::Point<float>{2.0f, 2.0f}));
      } else if (options.page == "main-menu" ||
                 options.page == "main-menu-badges") {
        const auto menu_position = slint::LogicalPosition(
            slint::Point<float>{window->get_minimum_window_width() - 29.0f, 27.0f});
        window->window().dispatch_pointer_press_event(
            menu_position, slint::PointerEventButton::Left);
        window->window().dispatch_pointer_release_event(
            menu_position, slint::PointerEventButton::Left);
        window->window().dispatch_pointer_move_event(
            slint::LogicalPosition(slint::Point<float>{2.0f, 2.0f}));
      } else if (options.page == "main-copy-tooltip" ||
                 options.page == "main-password-tooltip") {
        const bool copy = options.page == "main-copy-tooltip";
        window->window().dispatch_pointer_move_event(slint::LogicalPosition(
            slint::Point<float>{window->get_minimum_window_width() / 2 - (copy ? 48.0f : 38.0f),
                window->get_minimum_window_height() - 472.0f +
                    (copy ? 150.0f : 184.0f)}));
      } else if (options.page == "main-copy-released" ||
                 options.page == "main-copy-released-outside" ||
                 options.page == "main-keyboard-tab") {
        const auto copy_position = slint::LogicalPosition(slint::Point<float>{
            window->get_minimum_window_width() / 2 - 48.0f,
            window->get_minimum_window_height() - 472.0f + 150.0f});
        window->window().dispatch_pointer_move_event(copy_position);
        window->window().dispatch_pointer_press_event(
            copy_position, slint::PointerEventButton::Left);
        window->window().dispatch_pointer_release_event(
            copy_position, slint::PointerEventButton::Left);
        if (options.page != "main-copy-released") {
          window->window().dispatch_pointer_move_event(
              slint::LogicalPosition(slint::Point<float>{2.0f, 2.0f}));
        }
        if (options.page == "main-keyboard-tab") {
          // Traverse the remote ID input and focus the Connect button.
          for (int index = 0; index < 2; ++index) {
            window->window().dispatch_key_press_event("\t");
            window->window().dispatch_key_release_event("\t");
          }
        }
      }
      // Let settings scroll animations settle as well as hover/focus feedback.
      capture_settle_timer.start(slint::TimerMode::SingleShot,
                                std::chrono::milliseconds(
                                    options.page.rfind("settings", 0) == 0 ? 350 : 150), [&] {
        snapshot_written =
            WriteWindowSnapshot(*capture_window, options.snapshot_path.c_str());
        slint::quit_event_loop();
      });
    });
    slint::run_event_loop();
    return snapshot_written ? 0 : 7;
  }

  if (capture_stream || options.page == "server") {
    slint::run_event_loop();
  } else {
    window->run();
  }
  return 0;
}

// Sample the native window while the same resizable-window restoration used by
// the application runs.
bool VerifyMainWindowGeometry() {
  for (bool restore : {false, true}) {
    auto component = steerdesk::ui::MainWindow::create();
    auto &window = component->window();
    steerdesk::gallery::WindowState placement;
    placement.wall_size = slint::LogicalSize(slint::Size<float>{920.0f, 680.0f});
    const float width = component->get_minimum_window_width();
    const float height = component->get_minimum_window_height();
    if (width != 640.0f || height != 472.0f) return false;
    if (restore) {
      placement.BeginRestore();
      placement.PrepareForShow(
          window, true,
          placement.RestoreSize(true, window.scale_factor(), height, width),
          std::nullopt);
    }
    window.show();
    bool stable = true;
    int samples = 0;
    slint::Timer timer;
    timer.start(slint::TimerMode::Repeated, std::chrono::milliseconds(16), [&] {
      const auto actual = window.size();
      const auto expected = placement.RestoreSize(
          true, window.scale_factor(), height, width);
      if (samples > 0 &&
          (actual.width != expected.width || actual.height != expected.height)) {
        std::cerr << "Startup geometry changed: restore=" << restore
                  << " sample=" << samples << " actual=" << actual.width
                  << 'x' << actual.height << " expected=" << expected.width
                  << 'x' << expected.height << '\n';
        stable = false;
      }
      if (placement.RestoringNormal()) {
        if (!placement.NormalSizeRestored(actual, expected))
          window.set_size(expected);
      } else if (placement.Restoring()) {
        placement.FinishRestore(true, actual, false, false);
      }
      if (++samples == 20) slint::quit_event_loop();
    });
    slint::run_event_loop();
    timer.stop();
    window.hide();
    if (!stable || placement.Restoring()) return false;
  }
  return true;
}

// Exercise hit targets after the workbench layout change, rather than calling
// callbacks directly: overlapping surfaces must not swallow these actions.
bool VerifyWorkbenchActions() {
  auto window = steerdesk::ui::MainWindow::create();
  RegisterFontAwesome(window->window());
  const float width = 1080.0f;
  const float height = 760.0f;
  window->window().set_size(
      slint::LogicalSize(slint::Size<float>{width, height}));
  auto click = [&](float x, float y) {
    const auto position = slint::LogicalPosition(slint::Point<float>{x, y});
    window->window().dispatch_pointer_move_event(position);
    window->window().dispatch_pointer_press_event(
        position, slint::PointerEventButton::Left);
    window->window().dispatch_pointer_release_event(
        position, slint::PointerEventButton::Left);
  };
  const auto settle_early = [] {
    for (int i = 0; i < 12; ++i) {
      std::this_thread::sleep_for(std::chrono::milliseconds(4));
      slint::platform::update_timers_and_animations();
    }
  };
  settle_early();
  // Force a layout pass so hit testing sees computed geometry.
  (void)window->window().take_snapshot();
  int copies = 0, visibility_changes = 0, refreshes = 0, connections = 0;
  bool gallery_opened = false;
  window->on_copy_local_id([&] { ++copies; return true; });
  window->on_toggle_password_visibility([&] { ++visibility_changes; });
  window->on_refresh_password([&] { ++refreshes; });
  window->on_open_gallery([&] { gallery_opened = true; });
  window->set_remote_id_input("987 654 321");
  window->on_connect_requested([&](slint::SharedString id) {
    if (id == "987 654 321") ++connections;
  });
  // Compact sidebar is 64px; at 1080px it is 208px and the content area starts
  // at x=208. The redesigned start page stacks full-width cards below the
  // page toolbar: connect card at y=110, local card at y=298.
  const float content_x = 208.0f;
  const float cards_x = content_x + 28.0f;
  const float cards_width = width - content_x - 56.0f;
  const float column_width = (cards_width - 44.0f - 16.0f) / 2.0f;
  const float local_card_y = 110.0f + 188.0f;
  const float field_x = cards_x + 22.0f;
  const float field_y = local_card_y + 82.0f;
  const float password_x = cards_x + 22.0f + column_width + 16.0f;
  click(field_x + column_width - 42.0f, field_y + 21.0f);    // copy local ID
  const float password_row = field_y + 21.0f;
  click(password_x + column_width - 124.0f, password_row);    // toggle password
  click(password_x + column_width - 96.0f, password_row);     // refresh password
  click(password_x + column_width - 66.0f, password_row);     // reset password dialog
  if (copies != 1 || visibility_changes != 1 || refreshes != 1 ||
      !window->get_reset_password_open()) {
    std::cerr << "WNB1 copies=" << copies << " vis=" << visibility_changes
              << " refresh=" << refreshes << " reset=" << window->get_reset_password_open() << "\n";
    return false;
  }
  window->set_reset_password_open(false);
  window->set_password_change_pending(true);
  click(password_x + column_width - 96.0f, password_row);
  click(password_x + column_width - 66.0f, password_row);
  if (refreshes != 1 || window->get_reset_password_open()) {
    std::cerr << "WNB2 refresh=" << refreshes << " reset=" << window->get_reset_password_open() << "\n";
    return false;
  }
  window->set_password_change_pending(false);
  const float connect_center_x = cards_x + cards_width - 22.0f - 104.0f - 10.0f - 66.0f;
  const float add_center_x = cards_x + cards_width - 22.0f - 52.0f;
  click(connect_center_x, 206.0f);
  // Space activates the focused primary button; pending state blocks repeats.
  window->window().dispatch_key_press_event(" ");
  window->window().dispatch_key_release_event(" ");
  if (connections != 2) { std::cerr << "WNB3 connections=" << connections << "\n"; return false; }
  window->set_connection_pending(true);
  click(connect_center_x, 206.0f);
  if (connections != 2) { std::cerr << "WNB4 connections=" << connections << "\n"; return false; }
  window->set_connection_pending(false);
  // The home destination action routes to the devices page and opens its add dialog.
  click(add_center_x, 206.0f);
  if (window->get_active_page() != 2 || !window->get_gallery_adding()) {
    std::cerr << "WNB5 page=" << window->get_active_page()
              << " adding=" << window->get_gallery_adding() << "\n";
    return false;
  }
  window->set_gallery_adding(false);
  window->set_active_page(0);
  // Sidebar list starts at y=72 below the 72px brand header.
  click(104.0f, 125.0f);  // sidebar: 开始协助
  if (window->get_active_page() != 0) { std::cerr << "WNB6 page=" << window->get_active_page() << "\n"; return false; }
  gallery_opened = false;
  click(104.0f, 239.0f);  // sidebar: 全部设备
  // Sidebar rows: 开始协助 y=106..144, 全部设备 y=220..258 (see sidebar ScrollView).
  click(104.0f, 125.0f);  // sidebar: 开始协助
  if (window->get_active_page() != 0) { std::cerr << "WNB7b page=" << window->get_active_page() << "\n"; return false; }
  // The top bar menu opens settings as a flat page; both tabs switch.
  click(width - 46.0f, 27.0f);
  const float settings_x = width - 90.0f;
  const float settings_y = 60.0f + 6.0f + 15.0f;
  click(settings_x, settings_y);
  if (window->get_active_page() != 4 || !window->get_settings_open()) {
    std::cerr << "WNB8 page=" << window->get_active_page() << " settings="
              << window->get_settings_open() << "\n";
    return false;
  }
  const float settings_content_x = content_x;
  const float settings_content_width = width - content_x;
  const float settings_page_width = std::min(860.0f, settings_content_width - 48.0f);
  const float settings_page_x = settings_content_x + (settings_content_width - settings_page_width) / 2.0f;
  // Settings fills the content column below the 54px top bar; its header row
  // starts at y=20 inside the dialog.
  const float tabs_x = settings_page_x + settings_page_width - 240.0f;
  const float tab_y = 54.0f + 20.0f + 16.0f;
  click(tabs_x + 121.0f + 58.5f, tab_y);
  if (window->get_settings_tab() != 1) { std::cerr << "WNB9 tab=" << window->get_settings_tab() << "\n"; return false; }
  click(tabs_x + 2.0f + 58.5f, tab_y);
  if (window->get_settings_tab() != 0) { std::cerr << "WNB10 tab=" << window->get_settings_tab() << "\n"; return false; }
  window->set_gallery_settings_error("Unable to save settings. Please try again.");
  click(tabs_x + 121.0f + 58.5f, tab_y);
  click(tabs_x + 2.0f + 58.5f, tab_y);
  if (window->get_settings_tab() != 0) { std::cerr << "WNB11 tab=" << window->get_settings_tab() << "\n"; return false; }
  window->set_gallery_settings_error("");
  window->set_settings_open(false);
  window->set_active_page(0);
  slint::platform::update_timers_and_animations();
  steerdesk::ui::RecentConnection device{};
  device.remote_id = "987654321";
  device.display_name = "Workstation";
  device.online = true;
  window->set_recent_connections(
      std::make_shared<slint::VectorModel<steerdesk::ui::RecentConnection>>(
          std::vector{device}));
  bool recent_connected = false;
  window->on_recent_connect([&](slint::SharedString id) {
    recent_connected = id == "987654321";
  });
  // Recent connections now live on their own page (1), not the start page.
  window->set_active_page(1);
  // The card body (preview area) connects; actions sit bottom-right (9px inset).
  const auto settle = [] {
    for (int i = 0; i < 8; ++i) slint::platform::update_timers_and_animations();
  };
  const float card_left = content_x + 28.0f + 6.0f;
  const float card_top = 54.0f + 42.0f + 5.0f;
  settle();
  click(card_left + 100.0f, card_top + 40.0f);
  if (!recent_connected) { std::cerr << "WNB13 recent\n"; return false; }
  bool password_submitted = false, cancelled = false;
  window->on_connection_submit_password([&](slint::SharedString value, bool) {
    password_submitted = value == "654321";
  });
  window->on_connection_cancel([&] { cancelled = true; });
  window->set_connection_password("654321");
  window->set_connection_password_required(true);
  window->set_connection_dialog_open(true);
  const float prompt_card_width = 340.0f;
  const float prompt_x = (width - prompt_card_width) / 2.0f;
  const float prompt_y = (height - 236.0f) / 2.0f;
  const float action_y = prompt_y + 236.0f - 60.0f + 18.0f;
  click(prompt_x + prompt_card_width - 24.0f - 62.0f, action_y);
  click(prompt_x + 24.0f + 56.0f, action_y);
  if (!password_submitted || !cancelled) { std::cerr << "WNB14 sub=" << password_submitted << " cancel=" << cancelled << "\n"; return false; }
  window->set_connection_dialog_open(false);

  // Rounded frames must preserve editor focus, text bindings and Enter actions.
  auto type = [&](std::string_view text) {
    for (char character : text) {
      const slint::SharedString key(std::string(1, character).c_str());
      window->window().dispatch_key_press_event(key);
      window->window().dispatch_key_release_event(key);
    }
  };
  bool renamed = false;
  window->on_recent_edit_alias([&](slint::SharedString, slint::SharedString name) {
    renamed = name == "Office";
  });
  window->set_alias_input("");
  window->set_alias_open(true);
  click(width / 2.0f, (height - 160.0f) / 2.0f + 82.0f);
  type("Office\n");
  if (!renamed || window->get_alias_open()) {
    std::cerr << "WNB15 Alias editor did not accept the typed name; text="
              << std::string(window->get_alias_input()) << " open=" << window->get_alias_open() << '\n';
    return false;
  }

  bool added = false;
  window->on_gallery_add_device([&](slint::SharedString id,
      slint::SharedString password, slint::SharedString group, bool) {
    added = id == "123456789" && password == "123456" && group == "Lab";
    return added;
  });
  window->set_active_page(1);
  window->window().set_size(slint::LogicalSize(slint::Size<float>{640.0f, 472.0f}));
  window->set_gallery_adding(true);
  // The add-device dialog is centered in the gallery host (y=54, full width).
  click((640.0f - 400.0f) / 2.0f + 96.0f + 143.0f,
        54.0f + (472.0f - 54.0f - 306.0f) / 2.0f + 56.0f + 15.0f);
  type("123456789\n123456\nLab\n");
  if (!added || window->get_gallery_adding()) {
    std::cerr << "Add-device editors did not retain Enter focus traversal\n";
    return false;
  }
  return true;
}

bool VerifyDeviceLibraryActions() {
  auto window = steerdesk::ui::MainWindow::create();
  RegisterFontAwesome(window->window());
  const float width = 1080.0f;
  const float height = 760.0f;
  window->window().set_size(
      slint::LogicalSize(slint::Size<float>{width, height}));
  std::vector<steerdesk::ui::DeviceEntry> entries;
  for (int i = 0; i < 3; ++i) {
    steerdesk::ui::DeviceEntry entry{};
    entry.id = std::to_string(111111111 + i * 111111111);
    entry.name = "Device " + std::to_string(i + 1);
    entry.endpoint = entry.id;
    entry.platform = "windows";
    entry.online = entry.connected = true;
    entry.presence_known = true;
    entries.push_back(std::move(entry));
  }
  window->set_device_entries(
      std::make_shared<slint::VectorModel<steerdesk::ui::DeviceEntry>>(entries));
  window->set_gallery_groups(
      std::make_shared<slint::VectorModel<slint::SharedString>>(
          std::vector{slint::SharedString("全部设备"), slint::SharedString("工作室"),
                      slint::SharedString("办公室")}));
  window->set_gallery_group_counts(std::make_shared<slint::VectorModel<int>>(
      std::vector{3, 1, 1}));
  window->set_gallery_total_count(3);
  window->set_gallery_total_connected(3);
  window->set_gallery_total_online(3);
  window->set_active_page(2);
  auto click = [&](float x, float y) {
    const auto position = slint::LogicalPosition(slint::Point<float>{x, y});
    window->window().dispatch_pointer_move_event(position);
    window->window().dispatch_pointer_press_event(
        position, slint::PointerEventButton::Left);
    window->window().dispatch_pointer_release_event(
        position, slint::PointerEventButton::Left);
  };
  for (int i = 0; i < 12; ++i) {
    std::this_thread::sleep_for(std::chrono::milliseconds(4));
    slint::platform::update_timers_and_animations();
  }
  (void)window->window().take_snapshot();
  const float page_x = 208.0f;
  const float toolbar_y = 54.0f + 48.0f + 15.0f;
  const float card_w = (width - page_x - 56.0f - 26.0f) / 2.0f;
  const float card_x = page_x + 28.0f;
  const float card_y = 54.0f + 92.0f;
  const float card1_cx = card_x + card_w / 2.0f;
  const float card2_cx = card_x + card_w + 12.0f + card_w / 2.0f;
  const float card_cy = card_y + 33.0f;

  std::string opened;
  window->on_open_device([&](slint::SharedString id) { opened = id; });
  click(card1_cx, card_cy);
  if (opened != "111111111") {
    std::cerr << "DL1 card click opened='" << opened << "'\n";
    return false;
  }

  std::string swapped_source, swapped_target;
  window->on_gallery_swap([&](slint::SharedString source, slint::SharedString target) {
    swapped_source = source; swapped_target = target; return true;
  });
  opened.clear();
  const auto drag_start = slint::LogicalPosition(
      slint::Point<float>{card1_cx, card_cy});
  const auto drag_end = slint::LogicalPosition(
      slint::Point<float>{card2_cx, card_cy});
  window->window().dispatch_pointer_move_event(drag_start);
  window->window().dispatch_pointer_press_event(
      drag_start, slint::PointerEventButton::Left);
  window->window().dispatch_pointer_move_event(
      slint::LogicalPosition(slint::Point<float>{
          (card1_cx + card2_cx) / 2.0f, card_cy}));
  window->window().dispatch_pointer_move_event(drag_end);
  window->window().dispatch_pointer_release_event(
      drag_end, slint::PointerEventButton::Left);
  if (swapped_source != "111111111" || swapped_target != "222222222" ||
      !opened.empty()) {
    std::cerr << "DL2 drag source='" << swapped_source << "' target='"
              << swapped_target << "' opened='" << opened << "'\n";
    return false;
  }

  bool grouped = false;
  for (float x = page_x + 24.0f; x < page_x + 280.0f; x += 3.0f) {
    click(x, toolbar_y);
    if (window->get_gallery_group_index() == 1) { grouped = true; break; }
  }
  if (!grouped) {
    std::cerr << "DL3 group tab did not select index 1\n";
    return false;
  }

  bool manager_opened = false;
  for (float x = page_x + 260.0f; x < page_x + 460.0f; x += 3.0f) {
    click(x, toolbar_y);
    if (window->get_group_manager_open()) { manager_opened = true; break; }
  }
  if (!manager_opened) {
    std::cerr << "DL4 manage groups button did not open dialog\n";
    return false;
  }
  return true;
}

bool VerifyRemoteIdEditing() {
  auto window = steerdesk::ui::MainWindow::create();
  window->window().set_size(slint::LogicalSize(slint::Size<float>{
      window->get_minimum_window_width(), window->get_minimum_window_height()}));
  window->on_format_remote_id([](slint::SharedString text) { return text; });
  window->invoke_reset_remote_id();
  const auto key = [&](const slint::SharedString& text) {
    window->window().dispatch_key_press_event(text);
    window->window().dispatch_key_release_event(text);
  };
  const auto settle = [] {
    for (int i = 0; i < 10; ++i) {
      std::this_thread::sleep_for(std::chrono::milliseconds(2));
      slint::platform::update_timers_and_animations();
    }
  };
  settle(); // Let the initial timer state settle before the first user edit.
  for (char digit : std::string("1234")) {
    key(slint::SharedString(std::string(1, digit)));
    settle(); // Separate edits must not leave the formatter repeating.
  }
  if (std::string(window->get_remote_id_input()) != "1234") return false;
  window->window().dispatch_key_press_event(slint::platform::key_codes::Control);
  key("a");
  window->window().dispatch_key_release_event(slint::platform::key_codes::Control);
  settle(); // Formatting must not repeatedly collapse the selection.
  key("5");
  settle();
  return std::string(window->get_remote_id_input()) == "5";
}

} // namespace

int main() {
  {
    const CaptureOptions options = LoadCaptureOptions();
    if (options.enabled && IsRedesignCapturePage(options.page)) {
      auto platform = std::make_unique<RenderTestPlatform>();
      auto* screen = platform.get();
      slint::platform::set_platform(std::move(platform));
      auto redesign = steerdesk::ui::MainWindow::create();
      RegisterFontAwesome(redesign->window());
      redesign->window().set_size(slint::LogicalSize(slint::Size<float>{1120.0f, 760.0f}));
      screen->adapter->set_size(slint::PhysicalSize({1120, 760}));
      ConfigureMainCapturePage(redesign, options);
      if (!ConfigureRedesignDemo(redesign, options)) return 8;
      screen->adapter->Settle(30);
      std::ofstream out(options.snapshot_path, std::ios::binary);
      out << "P6\n" << screen->adapter->extent.width << ' '
          << screen->adapter->extent.height << "\n255\n";
      for (const auto& px : screen->adapter->pixels)
        out << px.r << px.g << px.b;
      return 0;
    }
  }
  if (!VerifyRemoteIdEditing()) {
    std::cerr << "Remote ID editor must preserve Ctrl+A selection after formatting\n";
    return 12;
  }
  const CaptureOptions capture_options = LoadCaptureOptions();
  if (!VerifyMainWindowGeometry()) {
    std::cerr << "Main window dimensions must stay stable through startup\n";
    return 11;
  }
  // Redesigned pages are captured on a fresh component so the workbench
  // hit-target checks below stay independent of the new layout.
  if (capture_options.enabled && IsRedesignCapturePage(capture_options.page)) {
    auto platform = std::make_unique<RenderTestPlatform>();
    auto* screen = platform.get();
    slint::platform::set_platform(std::move(platform));
    auto redesign = steerdesk::ui::MainWindow::create();
    RegisterFontAwesome(redesign->window());
    redesign->window().set_size(slint::LogicalSize(slint::Size<float>{1120.0f, 760.0f}));
    screen->adapter->set_size(slint::PhysicalSize({1120, 760}));
    slint::platform::update_timers_and_animations();
    screen->adapter->Settle(2);
    ConfigureMainCapturePage(redesign, capture_options);
    if (!ConfigureRedesignDemo(redesign, capture_options)) return 8;
    screen->adapter->Settle(30);
    {
      std::ofstream out(capture_options.snapshot_path, std::ios::binary);
      out << "P6\n" << screen->adapter->extent.width << ' '
          << screen->adapter->extent.height << "\n255\n";
      for (const auto& px : screen->adapter->pixels)
        out << px.r << px.g << px.b;
    }
    return 0;
  }
  if (!VerifyWorkbenchActions()) {
    std::cerr << "Workbench controls must retain their pointer and keyboard actions\n";
    return 10;
  }
  if (!VerifyDeviceLibraryActions()) {
    std::cerr << "Device library interactions must remain functional\n";
    return 13;
  }
  auto window = steerdesk::ui::MainWindow::create();
  auto stream = steerdesk::ui::StreamWindow::create();
  auto server = steerdesk::ui::ServerWindow::create();
  if (!RegisterFontAwesome(window->window()) ||
      !RegisterFontAwesome(stream->window()) ||
      !RegisterFontAwesome(server->window())) {
    return 1;
  }
  window->set_local_id("123 456 789");
  window->set_local_password("123456");
  window->set_connection_dialog_open(true);
  window->set_connection_password_required(true);
  window->set_custom_titlebar(true);
  window->set_settings_session_active(true);
  window->set_portable_service_settings_visible(true);
  assert(std::string(window->get_local_id()) == "123 456 789");
  assert(window->get_connection_dialog_open());
  assert(window->get_connection_password_required());
  assert(window->get_custom_titlebar());
  assert(window->get_settings_session_active());
  assert(window->get_portable_service_settings_visible());
  if (const char *snapshot_path =
          std::getenv("STEERDESK_MAIN_UI_SNAPSHOT")) {
    window->show();
    const bool snapshot_written =
        WriteWindowSnapshot(window->window(), snapshot_path);
    window->hide();
    if (!snapshot_written) {
      return 2;
    }
  }
  if (const char *snapshot_path =
          std::getenv("STEERDESK_MAIN_INACTIVE_UI_SNAPSHOT")) {
    window->set_window_active(false);
    window->show();
    const bool snapshot_written =
        WriteWindowSnapshot(window->window(), snapshot_path);
    window->hide();
    window->set_window_active(true);
    if (!snapshot_written) {
      return 3;
    }
  }
  window->set_settings_open(true);
  window->set_about_open(true);
  assert(window->get_settings_open());
  assert(window->get_about_open());
  if (const char *snapshot_path =
          std::getenv("STEERDESK_SETTINGS_UI_SNAPSHOT")) {
    window->set_about_open(false);
    window->set_connection_dialog_open(false);
    window->show();
    const bool snapshot_written =
        WriteWindowSnapshot(window->window(), snapshot_path);
    window->hide();
    if (!snapshot_written) {
      return 6;
    }
    window->set_connection_dialog_open(true);
    window->set_about_open(true);
  }
  window->set_remote_id_input("987654321");
  window->invoke_reset_remote_id();
  assert(std::string(window->get_remote_id_input()).empty());

  std::vector<steerdesk::ui::RecentConnection> connections;
  steerdesk::ui::RecentConnection connection{};
  connection.remote_id = "987654321";
  connection.display_name = "Office PC";
  connection.host_name = "office-pc";
  connection.online = true;
  connections.emplace_back(std::move(connection));
  window->set_recent_connections(
      std::make_shared<slint::VectorModel<steerdesk::ui::RecentConnection>>(
          std::move(connections)));
  assert(window->get_recent_connections()->row_count() == 1);

  bool connect_requested = false;
  window->on_connect_requested([&](slint::SharedString remote_id) {
    connect_requested = std::string(remote_id) == "987654321";
  });
  window->invoke_connect_requested("987654321");
  assert(connect_requested);

  bool password_submitted = false;
  window->on_connection_submit_password(
      [&](slint::SharedString password, bool remember) {
        password_submitted = std::string(password) == "654321" && remember;
      });
  window->invoke_connection_submit_password("654321", true);
  assert(password_submitted);

  stream->set_session_title("Remote host (123456789)");
  stream->set_custom_titlebar(true);
  stream->set_native_video_enabled(true);
  stream->set_window_maximized(true);
  assert(stream->get_session_title() == "Remote host (123456789)");
  assert(stream->get_custom_titlebar());
  assert(stream->get_native_video_enabled());
  assert(stream->get_window_maximized());
  // Keep snapshots on the CPU-rendered UI path; the native Metal video view
  // is intentionally outside Slint's component snapshot.
  stream->set_native_video_enabled(false);
  if (const char *snapshot_path =
          std::getenv("STEERDESK_STREAM_UI_SNAPSHOT")) {
    stream->set_window_maximized(false);
    stream->show();
    const bool snapshot_written =
        WriteWindowSnapshot(stream->window(), snapshot_path);
    stream->hide();
    stream->set_window_maximized(true);
    if (!snapshot_written) {
      return 4;
    }
  }
  if (const char *snapshot_path =
          std::getenv("STEERDESK_STREAM_INACTIVE_UI_SNAPSHOT")) {
    stream->set_window_maximized(false);
    stream->set_window_active(false);
    stream->show();
    const bool snapshot_written =
        WriteWindowSnapshot(stream->window(), snapshot_path);
    stream->hide();
    stream->set_window_active(true);
    stream->set_window_maximized(true);
    if (!snapshot_written) {
      return 5;
    }
  }

  bool maximize_requested = false;
  stream->on_toggle_maximize_stream_window(
      [&] { maximize_requested = true; });
  stream->invoke_toggle_maximize_stream_window();
  assert(maximize_requested);

  bool keyboard_focus_changed = false;
  bool keyboard_input_received = false;
  stream->on_keyboard_focus_changed(
      [&](bool focused) { keyboard_focus_changed = focused; });
  stream->on_key_input(
      [&](slint::SharedString text, bool pressed, bool, bool, bool, bool) {
        keyboard_input_received = std::string(text) == "a" && pressed;
      });
  stream->window().set_size(
      slint::LogicalSize(slint::Size<float>{1280.0f, 720.0f}));
  stream->window().dispatch_pointer_press_event(
      slint::LogicalPosition(slint::Point<float>{640.0f, 360.0f}),
      slint::PointerEventButton::Left);
  stream->window().dispatch_pointer_release_event(
      slint::LogicalPosition(slint::Point<float>{640.0f, 360.0f}),
      slint::PointerEventButton::Left);
  stream->window().dispatch_key_press_event("a");
  assert(keyboard_focus_changed);
  assert(keyboard_input_received);

  stream->window().dispatch_key_release_event("a");

  steerdesk::ui::FileTransferEntry transfer;
  transfer.name = "archive.zip";
  transfer.status = "Sending";
  transfer.progress = 0.5f;
  transfer.speed = "1.0 mbps";
  transfer.size = "2.00 MB";
  stream->set_file_transfers(
      std::make_shared<
          slint::VectorModel<steerdesk::ui::FileTransferEntry>>(
          std::vector{transfer}));
  stream->set_file_transfer_visible(true);
  steerdesk::ui::NetworkStatsRow video_stats;
  video_stats.label = "Video";
  video_stats.inbound = "427 kbps";
  video_stats.outbound = "5 kbps";
  video_stats.loss_rate = "0%";
  stream->set_stats_rows(
      std::make_shared<
          slint::VectorModel<steerdesk::ui::NetworkStatsRow>>(
          std::vector{video_stats}));
  stream->set_stats_fps("53");
  stream->set_stats_resolution("3024x1964");
  stream->set_stats_connection_mode("Direct");
  stream->set_stats_visible(true);
  stream->set_fullscreen_enabled(true);
  assert(stream->get_file_transfers()->row_count() == 1);
  assert(stream->get_file_transfer_visible());
  assert(stream->get_stats_rows()->row_count() == 1);
  assert(std::string(stream->get_stats_fps()) == "53");
  assert(std::string(stream->get_stats_resolution()) == "3024x1964");
  assert(std::string(stream->get_stats_connection_mode()) == "Direct");
  assert(stream->get_stats_visible());
  assert(stream->get_fullscreen_enabled());

  bool display_switched = false;
  stream->on_switch_display(
      [&](int index) { display_switched = index == 1; });
  stream->invoke_switch_display(1);
  assert(display_switched);

  auto &stream_strings = stream->global<steerdesk::ui::StreamStrings>();
  stream_strings.set_open_display_window("Open in separate window");
  stream_strings.set_expand_control("Expand Control Bar");
  assert(std::string(stream_strings.get_open_display_window()) == "Open in separate window");
  assert(std::string(stream_strings.get_expand_control()) ==
         "Expand Control Bar");

  steerdesk::ui::ControllerEntry controller;
  controller.remote_id = "123456789";
  controller.display_name = "Remote host";
  server->set_controllers(
      std::make_shared<slint::VectorModel<steerdesk::ui::ControllerEntry>>(
          std::vector{controller}));
  server->set_file_transfer_visible(true);
  server->set_sending_file(true);
  server->set_file_progress(0.5f);
  server->set_current_file_name("archive.zip");
  server->set_file_size_text("1.00 MB / 2.00 MB");
  assert(server->get_controllers()->row_count() == 1);
  assert(server->get_file_transfer_visible());
  assert(server->get_sending_file());
  assert(server->get_file_progress() == 0.5f);

  bool controller_selected = false;
  server->on_controller_selected(
      [&](int index) { controller_selected = index == 0; });
  server->invoke_controller_selected(0);
  assert(controller_selected);

  if (capture_options.enabled) {
    return RunCaptureMode(capture_options, window, stream, server);
  }

  return 0;
}
