// The Final Putt: Tiger Woods PGA TOUR 14 (Xbox 360) - ReXGlue recompiled project

#include <windows.h>
#include <shellapi.h>

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <string>
#include <string_view>
#include <system_error>
#include <thread>
#include <vector>

#include <rex/app/title_app.h>
#include <rex/filesystem/file_system.h>
#include <rex/logging/log_category.h>
#include <rex/logging/logger.h>
#include <rex/path_settings.h>
#include <rex/setting.h>
#include <rex/string/text.h>
#include <rex/ui/ui_system.h>
#include <rex/utility.h>

#include "data_folder.h"
#include "disc.h"
#include "generated/default/tw14_init.h"
#include "launcher.h"
#include "online.h"
#include "saves.h"

REXLOG_CATEGORY(tw14, "Tiger Woods 14 port")
REXLOG_TABLE(kTw14Log, tw14)

// The port's own settings, under tw14.
class PortSettings : public rex::SettingOwner {
 public:
  PortSettings() : rex::SettingOwner("tw14") {}

  REX_SETTING(i32, frame_rate, 60,
              "Frames per second on a course: 30 as on the console, or 60 (smoother)",
              rex::Range{30, 60});
  REX_SETTING(std::string, discord_name, "",
              "The Discord account the launcher signed in with, empty: play offline");
  REX_SETTING(std::string, voice, "listen",
              "Voice chat: off, listen (hears the others, no microphone), or talk");
  REX_SETTING(std::string, server_override, "",
              "Another server than the port's own, address[:port]");
};

static int BackCode() {
  return online::IsElsewhere() ? launcher::kElsewhere : launcher::kBackToLauncher;
}

// Escape in the game: ends it and goes back to the launcher.
class EscapeKey final : public rex::ui::IUIEventListener {
 public:
  void OnUIEvent(const rex::ui::UIEvent&) override {}

  void OnInputEvent(rex::InputEvent& event) override {
    if (event.type != rex::InputEvent::Type::kKeyDown || event.key != rex::VirtualKey::kEscape ||
        event.repeat) {
      return;
    }
    // A prompt, such as the console's keyboard for a player name, has its own use for the key.
    if (rex::ui::IUISystem* ui = REX_UI(); ui && ui->IsExclusiveInputActive()) {
      return;
    }
    event.handled = true;
    Leave();
  }

 private:
  void Leave() {
    if (leaving_.exchange(true)) {
      return;
    }
    REXLOG_CAT_INFO(rex::log::tw14, "Escape: back to the launcher");
    launcher::CallForward();
    std::thread([] {
      using std::chrono::milliseconds;
      // A save in progress is finished first: closed for a quarter of a second, or 8 seconds in all.
      for (int closed = 0, total = 0; closed < 5 && total < 160; ++total) {
        closed = IsSaveOpen() ? 0 : closed + 1;
        std::this_thread::sleep_for(milliseconds(50));
      }
      if (IsSaveOpen()) {
        REXLOG_CAT_ERROR(rex::log::tw14, "A save was still open after 8 seconds");
      }
      rex::app::RequestShutdown(BackCode());
      std::this_thread::sleep_for(std::chrono::seconds(15));
      REXLOG_CAT_ERROR(rex::log::tw14, "The game did not end within 15 seconds and is stopped");
      TerminateProcess(GetCurrentProcess(), launcher::kBackToLauncher);
    }).detach();
  }

  std::atomic<bool> leaving_{false};
};

class Tw14App : public rex::app::TitleApp {
 public:
  Tw14App() : TitleApp("tw14", GetRecompiledModule()) {}

 protected:
  rex::Result<void> OnConfigure(rex::SettingsRegistry& settings) override {
    REX_TRY_VOID(TitleApp::OnConfigure(settings));
    if (auto registered = settings.Register(port_settings_); !registered) {
      return rex::Err(registered.error());
    }
    if (const std::filesystem::path disc = FindDisc(); !disc.empty()) {
      REX_TRY_VOID(settings.SetText(rex::SettingLayer::kTitle, "title.game_root",
                                    disc.generic_string()));
    }
    REX_TRY_VOID(settings.SetText(rex::SettingLayer::kTitle, "ui.title", "The Final Putt"));
    // The keyboard works as controller 1, next to a real one.
    REX_TRY_VOID(settings.SetText(rex::SettingLayer::kTitle, "hid.mnk_mode", "true"));
    // The game draws a golfer's face texture once. With background compiling the SDK skips draws
    // whose shaders aren't ready, so with an empty shader cache the face stayed black.
    REX_TRY_VOID(settings.SetText(rex::SettingLayer::kTitle,
                                  "gpu.xenos.async_shader_compilation", "false"));
    // On a course the CPU reads the face texture back after the GPU has drawn it. Without this
    // the face is black and the neck red.
    REX_TRY_VOID(
        settings.SetText(rex::SettingLayer::kTitle, "gpu.xenos.readback_resolve", "once"));
    // Heavy courses at 1440p: about 41 to 60 fps with Vulkan, 2 to 3 ms less GPU time with Direct3D 12.
    REX_TRY_VOID(settings.SetText(rex::SettingLayer::kTitle, "gpu.xenos.early_uploads", "true"));
    return REX_LOGGER().AddCategories(rex::log::kTw14Log);
  }

  rex::Result<void> OnInit() override {
    REX_TRY_VOID(TitleApp::OnInit());
    escape_guard_ = GetUI().AddEventListener(escape_);
    return rex::Ok();
  }

  void OnShutdown() override {
    escape_guard_ = {};
    TitleApp::OnShutdown();
  }

  void OnRelease() override {
    online::Stop();
    REX_LOGGER().RemoveCategories(rex::log::kTw14Log);
    TitleApp::OnRelease();
  }

  // The game ended by itself: the launcher comes back, and says so if the game stopped on an error.
  void OnTitleExit(rex::kernel::TitleExitReason reason) override {
    REXLOG_CAT_INFO(rex::log::tw14, "The game ended: {}", rex::kernel::GetTitleExitReasonName(reason));
    const bool wanted = reason == rex::kernel::TitleExitReason::kNormalExit ||
                        reason == rex::kernel::TitleExitReason::kHardExit;
    rex::app::RequestShutdown(wanted ? BackCode() : launcher::kGameStopped);
  }

  // Errors go to the log only, never to a dialog that blocks the screen.
  void ReportError(std::string_view message) override {
    REXLOG_CAT_ERROR(rex::log::tw14, "{}", message);
  }

  rex::platform::CrashReporterOptions GetCrashOptions() override {
    rex::platform::CrashReporterOptions options = TitleApp::GetCrashOptions();
    options.show_dialog = false;
    return options;
  }

  // As in NHL 11: the game's own cache partition driver calls IoCreateDevice, which the SDK only
  // stubs. Host folders at the device paths take its place.
  rex::Result<void> OnTitleLaunch(rex::kernel::TitleRuntime& title) override {
    REX_TRY_VOID(TitleApp::OnTitleLaunch(title));
    const std::string other = port_settings_.server_override.Get();
    online::Start(other.empty() ? online::kServer : other, !port_settings_.discord_name.Get().empty());
    constexpr std::array<std::string_view, 2> kDevices{"cache0", "cache1"};
    for (const std::string_view name : kDevices) {
      const std::filesystem::path folder = REX_PATHS().cache_root.Get() / "utility_drive" / name;
      std::error_code error;
      std::filesystem::create_directories(folder, error);
      rex::filesystem::MountEntry entry;
      entry.path = std::string("\\Device\\").append(name);
      entry.type = rex::filesystem::ProviderType::kHostDirectory;
      entry.source = folder;
      entry.flags = rex::filesystem::MountFlags::kWritable;
      REX_TRY_VOID(title.GetFileSystem().Mount(entry));
    }
    return rex::Ok();
  }

 private:
  PortSettings port_settings_;
  EscapeKey escape_;
  rex::ScopeGuard escape_guard_;
};

// The command line with the SDK's folders and its settings file moved to the data folder. What the
// player's own arguments say about them comes later and wins.
static rex::CLIArgList WithDataFolder(const rex::CLIArgList& args, const std::filesystem::path& data) {
  const auto option = [&](std::string_view name, const char* place) {
    return std::string(name) + "=" + rex::string::PathToUTF8(data / place);
  };
  std::vector<std::string> list{
      option("--app.config_file", "tw14.toml"), option("--app.user_root", "saves"),
      option("--app.cache_root", "cache"), option("--app.log_root", "logs")};
  for (const std::string& argument : args.GetAll()) {
    if (!argument.starts_with("--data=")) {
      list.push_back(argument);
    }
  }
  return rex::CLIArgList::Parse(list);
}

// Without arguments the program is the launcher. The launcher runs it again as the game. With
// arguments (settings, for tests and shortcuts) the game starts at once. --launcher before them opens
// the launcher, which hands the rest to the game. --data=<folder> is for both (data_folder.h).
// RecompLauncher gets the launcher only with --launcher.
static int Start(const rex::CLIArgList& args) {
  std::vector<std::wstring> arguments;
  int count = 0;
  if (LPWSTR* list = CommandLineToArgvW(GetCommandLineW(), &count)) {
    arguments.assign(list + std::min(count, 1), list + count);
    LocalFree(list);
  }
  const bool asked = std::erase(arguments, L"--launcher") != 0;
  constexpr std::wstring_view kData = L"--data=";
  std::filesystem::path data = DataFolder();
  std::erase_if(arguments, [&](const std::wstring& argument) {
    if (!argument.starts_with(kData)) {
      return false;
    }
    data = argument.substr(kData.size());
    return true;
  });
  if (!data.empty()) {
    SetDataFolder(data);
    data = DataFolder();
  }
  if (asked || (arguments.empty() && !launcher::IsWaiting() && !IsFromRecompLauncher())) {
    return launcher::Run(arguments);
  }
  int code = 0;
  {
    Tw14App app;
    const bool ready = static_cast<bool>(app.Init(data.empty() ? args : WithDataFolder(args, data)));
    const bool launched = ready && app.LaunchTitle();
    if (launched) {
      app.Run();
    }
    code = app.Shutdown();
    if (ready && !launched && IsFromRecompLauncher()) {
      code = launcher::kNoGame;
    }
  }
  if ((code == launcher::kBackToLauncher || code == launcher::kElsewhere) && !launcher::IsWaiting() &&
      !IsFromRecompLauncher()) {
    launcher::Start(arguments);
  }
  return code;
}

REX_DETAIL_ENTRY_POINTS(Start)
