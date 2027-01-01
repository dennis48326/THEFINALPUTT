// The Final Putt, the launcher: a putting green seen from above. The ball starts the game by rolling
// into the cup; the view moves to one side for the settings, a scorecard, and to the other for the
// controls, a page of a yardage book. The game runs in a second process of this program, and the
// launcher comes back when that ends.

#ifndef UNICODE
#define UNICODE
#endif

#include "launcher.h"

#include <windows.h>
#include <windowsx.h>
#include <d2d1_1.h>
#include <d2d1helper.h>
#include <d3d11.h>
#include <dwmapi.h>
#include <dwrite_3.h>
#include <dxgi1_3.h>
#include <wrl/client.h>
#include <xinput.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <functional>
#include <map>
#include <random>
#include <tuple>

#include "data_folder.h"
#include "disc.h"
#include "live360.h"
#include "live_discord.h"
#include "online.h"
#include "settings_file.h"

#undef near
#undef far

namespace launcher {
namespace {

using Microsoft::WRL::ComPtr;
using D2D1::ColorF;
using D2D1::Ellipse;
using D2D1::Matrix3x2F;
using D2D1::Point2F;
using D2D1::RectF;
using D2D1::RoundedRect;

constexpr wchar_t kClass[] = L"FinalPuttLauncher";
constexpr wchar_t kWaitingVariable[] = L"TW14_LAUNCHER";
constexpr UINT kComeForward = WM_APP;
constexpr wchar_t kTitleFont[] = L"Constantia";
constexpr wchar_t kTextFont[] = L"Segoe UI";

// The view, in units that the window scales.
constexpr float kWidth = 1280, kHeight = 720;
constexpr float kTop = 76;  // above it the window can be dragged
constexpr D2D1_POINT_2F kBallSpot{300, 470}, kCup{968, 414};
constexpr float kBall = 62, kCupRadius = 128;
constexpr double kRollTime = 1.7, kDropTime = 0.3;

constexpr UINT32 kPaper = 0xF6F1DF, kInk = 0x1D3527, kPencil = 0x3B4A8C, kFlag = 0xCE3F20, kNight = 0x0B2417;

enum Page { kControls = -2, kOnline = -1, kHome = 0, kSettings = 1 };
constexpr int kPages = 4;

double Now() {
  static LARGE_INTEGER frequency = [] {
    LARGE_INTEGER value;
    QueryPerformanceFrequency(&value);
    return value;
  }();
  LARGE_INTEGER count;
  QueryPerformanceCounter(&count);
  return static_cast<double>(count.QuadPart) / static_cast<double>(frequency.QuadPart);
}

float Ease(double t) {
  const float left = 1.0f - static_cast<float>(std::clamp(t, 0.0, 1.0));
  return 1.0f - left * left * left;
}

struct Row {
  const wchar_t* name;
  std::vector<std::wstring> choices;  // empty for the volume
  int value = 0;
  std::wstring note;
};
enum { kDetail, kRate, kDriver, kScreen, kVolume, kVoice, kVibration, kRows };
constexpr float kRowTop = 190, kRowStep = 57, kRowLeft = kWidth + 216, kValueLeft = kRowLeft + 230;
constexpr float kValueWidth = 590;

struct Binding {
  const wchar_t* keys;
  const wchar_t* pad;
  const wchar_t* use;
};
// From the game's own manual, and the SDK's keys for the keyboard.
constexpr Binding kBindings[] = {
    {L"Space", L"A", L"Choose, address the ball"},
    {L"Backspace", L"B", L"Go back, step away from the ball"},
    {L"S, then W", L"Left stick down, then up", L"Swing, once you address the ball"},
    {L"Shift + arrows", L"D-pad", L"Move the aiming point, use menus"},
    {L"Q   E", L"Left, right trigger", L"Change club"},
    {L"W   S", L"Left stick up, down", L"Zoom to the target, check the lie"},
    {L"Arrows", L"Right stick", L"Stance, or where the club strikes the ball"},
    {L"L", L"X", L"Change the shot, hold to reset the aim"},
    {L"1", L"Left bumper", L"Putt preview"},
    {L"F", L"Press the left stick", L"Practice swing"},
    {L"P", L"Y", L"Pro tip in a practice round"},
    {L"Enter", L"Start", L"Pause"},
};

ComPtr<ID2D1LinearGradientBrush> Linear(ID2D1RenderTarget* t, D2D1_POINT_2F a, D2D1_POINT_2F b,
                                        std::vector<D2D1_GRADIENT_STOP> stops);
Matrix3x2F Now2x3(ID2D1RenderTarget* t) {
  D2D1_MATRIX_3X2_F now;
  t->GetTransform(&now);
  return *Matrix3x2F::ReinterpretBaseType(&now);
}

class Window {
 public:
  explicit Window(const std::vector<std::wstring>& arguments)
      : arguments_(arguments),
        program_(ProgramPath()),
        settings_(SettingsPath()),
        have_game_(FindGame()) {}

  int Run();

 private:
  static LRESULT CALLBACK Entry(HWND window, UINT message, WPARAM w, LPARAM l) {
    auto* self = reinterpret_cast<Window*>(GetWindowLongPtrW(window, GWLP_USERDATA));
    return self ? self->On(message, w, l) : DefWindowProcW(window, message, w, l);
  }
  LRESULT On(UINT message, WPARAM w, LPARAM l);

  // Input
  void Key(WPARAM key, bool repeat);
  void PollPad();
  void Hover(float x, float y);
  void Click(float x, float y);
  void DragVolume(float x);
  void GoTo(int page);
  void Change(int row, int by);
  void SetRow(int row, int value);
  void LoadSettings();
  void StoreRow(int row);

  // The account
  struct Button {
    std::wstring text;
    void (Window::*press)();
  };
  std::string Server() const;
  void AskServer();
  void SignIn();
  void SignOut();
  void OpenAgain();
  std::vector<Button> Buttons() const;
  void WatchAccount();

  // The game
  void Play();
  void StartGame();
  void WatchGame();
  void GameEnded(DWORD code);

  // Drawing
  void Draw();
  void DrawGreen(ID2D1RenderTarget* t);
  void DrawGrass(ID2D1RenderTarget* t, ID2D1Geometry* inside, int blades, float length, UINT32 dark, UINT32 light,
                 float strength);
  void DrawWater(ID2D1RenderTarget* t);
  void DrawBunker(ID2D1RenderTarget* t);
  void DrawNav();
  void DrawPutt();
  void DrawBall(D2D1_POINT_2F at, float r, float lift, float dark, float words);
  void RollTo(D2D1_POINT_2F at);
  void DrawHome();
  void DrawPaper(D2D1_RECT_F box);
  void PencilRing(D2D1_RECT_F box, float part, int seed);
  void DrawSettings();
  void DrawControls();
  void DrawOnline();
  ComPtr<ID2D1PathGeometry> Shape(const std::vector<D2D1_POINT_2F>& points, bool closed);
  void Text(const std::wstring& text, D2D1_RECT_F box, float size, UINT32 color, int align = 0,
            int weight = 600, const wchar_t* font = kTextFont, float alpha = 1.0f);
  ID2D1SolidColorBrush* Brush(UINT32 color, float alpha = 1.0f) {
    brush_->SetColor(ColorF(color, alpha));
    return brush_.Get();
  }
  bool CreateTarget();
  bool Animating() const;

  static std::filesystem::path ProgramPath() {
    std::wstring name(32768, L'\0');
    name.resize(GetModuleFileNameW(nullptr, name.data(), static_cast<DWORD>(name.size())));
    return name;
  }

  std::filesystem::path SettingsPath() const {
    const std::filesystem::path data = DataFolder();
    return (data.empty() ? program_.parent_path() : data) / "tw14.toml";
  }
  // The disc named on the command line, or else the one that is found.
  bool FindGame() const {
    for (const std::wstring& argument : arguments_) {
      if (argument.starts_with(L"--game_data_root=") || argument.starts_with(L"--title.game_root=")) {
        const std::filesystem::path game = argument.substr(argument.find(L'=') + 1);
        std::error_code error;
        return std::filesystem::exists(std::filesystem::is_directory(game, error) ? game / "default.xex" : game, error);
      }
    }
    return !FindDisc().empty();
  }

  std::vector<std::wstring> arguments_;
  std::filesystem::path program_;
  SettingsFile settings_;
  bool have_game_;

  HWND window_ = nullptr;
  float scale_ = 1;
  bool motion_ = true;
  ComPtr<ID2D1Factory1> d2d_;
  ComPtr<IDWriteFactory> dwrite_;
  ComPtr<ID2D1DeviceContext> target_;
  ComPtr<IDXGISwapChain1> chain_;
  ComPtr<ID2D1SolidColorBrush> brush_;
  ComPtr<ID2D1Bitmap> world_;  // the ground, three views wide
  ID2D1RenderTarget* t_ = nullptr;  // where Text and Brush draw
  std::map<std::tuple<int, int, int, const wchar_t*>, ComPtr<IDWriteTextFormat>> formats_;

  int page_ = kHome;
  float from_ = 0, camera_ = 0;
  double moved_ = -10;
  std::array<Row, kRows> rows_;
  int row_ = 0;
  int hover_row_ = -1, hover_choice_ = -1, hover_tab_ = -9;
  bool hover_ball_ = false, hover_quit_ = false, hover_minimize_ = false;
  bool quit_focus_ = false, by_key_ = false, dragging_ = false;
  float lift_ = 0;
  int button_ = 0, hover_button_ = -1;  // on the Online page
  int account_ = -1;                    // the LdState drawn last
  std::string player_;                  // the Discord account, empty: not signed in
  int ring_row_ = -1;  // the row whose choice is being circled
  double ring_since_ = -10;
  std::array<std::array<float, 3>, 3> spin_{{{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}};  // how the ball lies
  D2D1_POINT_2F rolled_ = kBallSpot;
  bool pad_ = false;
  WORD pad_held_ = 0xFFFF;
  double pad_repeat_ = 0, pad_scan_ = 0;

  enum class State { kIdle, kRoll, kStarting, kPlaying, kLeaving } state_ = State::kIdle;
  double state_since_ = -10;
  double placed_ = -10;    // the ball was set back on its spot
  double seen_ = 0;        // the game's window appeared
  HANDLE game_ = nullptr;
  DWORD game_id_ = 0;
  ULONGLONG game_started_ = 0;
  std::wstring message_;
  bool bad_news_ = false;
};

// ---------------------------------------------------------------------------------------------------
// Settings

void Window::LoadSettings() {
  settings_ = SettingsFile(SettingsPath());
  player_ = settings_.Get("tw14.discord_name", "");
  const auto number = [&](const char* key, const char* fallback) {
    return std::atof(settings_.Get(key, fallback).c_str());
  };
  rows_[kDetail] = {L"Picture", {L"Original  720p", L"Double  1440p"}};
  rows_[kDetail].value = number("gpu.resolution_scale_x", "1") >= 2;
  rows_[kRate] = {L"Course speed", {L"30 fps  original", L"60 fps  smoother"}};
  rows_[kRate].value = settings_.Get("tw14.frame_rate", "60") != "30";
  rows_[kDriver] = {L"Graphics", {L"Direct3D 12", L"Vulkan"}};
  rows_[kDriver].value = settings_.Get("gpu.driver", "any") == "vulkan";
  rows_[kScreen] = {L"Display", {L"Full screen", L"Window"}};
  rows_[kScreen].value = settings_.Get("ui.fullscreen", "true") == "false";
  rows_[kVolume] = {L"Volume", {}};
  rows_[kVolume].value =
      std::clamp(static_cast<int>(std::lround(number("apu.gain", "1.0") * 20)) * 5, 0, 100);
  rows_[kVoice] = {L"Voice chat", {L"Off", L"Listen", L"Talk"}};
  const std::string voice = settings_.Get("tw14.voice", "listen");
  rows_[kVoice].value = voice == "talk" ? 2 : voice == "off" ? 0 : 1;
  rows_[kVibration] = {L"Vibration", {L"On", L"Off"}};
  rows_[kVibration].value = settings_.Get("hid.vibration", "true") == "false";
}

void Window::StoreRow(int row) {
  const int value = rows_[row].value;
  switch (row) {
    case kDetail:
      settings_.Set("gpu.resolution_scale_x", value ? "2" : "1");
      settings_.Set("gpu.resolution_scale_y", value ? "2" : "1");
      break;
    case kRate:
      settings_.Set("tw14.frame_rate", value ? "60" : "30");
      break;
    case kDriver:
      settings_.Set("gpu.driver", value ? "vulkan" : "d3d12", true);
      break;
    case kScreen:
      settings_.Set("ui.fullscreen", value ? "false" : "true");
      break;
    case kVolume:
      settings_.Set("apu.gain", std::to_string(value / 100) + (value % 100 < 10 ? ".0" : ".") +
                                    std::to_string(value % 100));
      break;
    case kVoice:
      settings_.Set("tw14.voice", value == 2 ? "talk" : value ? "listen" : "off", true);
      break;
    case kVibration:
      settings_.Set("hid.vibration", value ? "false" : "true");
      break;
    default:
      break;
  }
  if (!settings_.Save()) {
    bad_news_ = true;
    message_ = L"The settings could not be saved to tw14.toml.";
  }
}

void Window::SetRow(int row, int value) {
  if (value == rows_[row].value) {
    return;
  }
  rows_[row].value = value;
  ring_row_ = row;
  ring_since_ = Now();
  StoreRow(row);
}

void Window::Change(int row, int by) {
  const int top = row == kVolume ? 100 : static_cast<int>(rows_[row].choices.size()) - 1;
  SetRow(row, std::clamp(rows_[row].value + by * (row == kVolume ? 5 : 1), 0, top));
}

// ---------------------------------------------------------------------------------------------------
// The account (live_discord.h). The game signs in with this PC's key by itself.

std::string Window::Server() const {
  std::string server = settings_.Get("tw14.server_override", "");
  constexpr std::wstring_view kArgument = L"--tw14.server_override=";
  for (const std::wstring& argument : arguments_) {
    if (argument.starts_with(kArgument)) {
      server.assign(argument.begin() + kArgument.size(), argument.end());
    }
  }
  char full[256];
  l3_server(server.empty() ? online::kServer : server.c_str(), full, sizeof(full));
  return full;
}

void Window::AskServer() { ld_ask(Server().c_str()); }
void Window::SignIn() { ld_link(Server().c_str()); }
void Window::SignOut() { ld_unlink(Server().c_str()); }
void Window::OpenAgain() { ld_open_browser(); }

std::vector<Window::Button> Window::Buttons() const {
  switch (ld_state()) {
    case LD_UNLINKED: return {{L"Sign in with Discord", &Window::SignIn}};
    case LD_BROWSER: return {{L"Open the page again", &Window::OpenAgain}, {L"Cancel", &Window::AskServer}};
    case LD_LINKED: return {{L"Sign out", &Window::SignOut}};
    case LD_NAMES:
    case LD_FAILED: return {{L"Try again", &Window::AskServer}};
    default: return {};
  }
}

void Window::WatchAccount() {
  const LdState now = ld_state();
  if (now == LD_IDLE && page_ == kOnline) {
    AskServer();
  }
  if (now == account_) {
    return;
  }
  account_ = now;
  button_ = 0;
  hover_button_ = -1;
  InvalidateRect(window_, nullptr, FALSE);
  if (now != LD_LINKED && now != LD_UNLINKED && now != LD_NAMES) {
    return;  // not known: the account of the last time stays
  }
  char name[64] = "";
  if (now == LD_LINKED) {
    ld_name(name, sizeof(name));
  }
  if (player_ != name) {
    player_ = name;
    settings_.Set("tw14.discord_name", player_, true);
    if (!settings_.Save()) {
      message_ = L"The settings could not be saved. Is tw14.toml read-only?";
      bad_news_ = true;
    }
  }
}

// ---------------------------------------------------------------------------------------------------
// The game

void Window::Play() {
  if (state_ != State::kIdle) {
    return;
  }
  if (page_ != kHome) {
    GoTo(kHome);
    return;
  }
  if (!have_game_) {
    return;
  }
  message_.clear();
  state_ = State::kRoll;
  state_since_ = Now();
  rolled_ = kBallSpot;
}

void Window::StartGame() {
  state_ = State::kStarting;
  state_since_ = Now();
  seen_ = 0;
  std::wstring line = L"\"" + program_.wstring() + L"\"";
  for (const std::wstring& argument : arguments_) {
    line += L" \"" + argument + L"\"";
  }
  SetEnvironmentVariableW(kWaitingVariable,
                          std::to_wstring(reinterpret_cast<uintptr_t>(window_)).c_str());
  STARTUPINFOW startup{.cb = sizeof(startup)};
  PROCESS_INFORMATION process{};
  const BOOL started = CreateProcessW(program_.c_str(), line.data(), nullptr, nullptr, FALSE, 0,
                                      nullptr, nullptr, &startup, &process);
  SetEnvironmentVariableW(kWaitingVariable, nullptr);
  if (!started) {
    state_ = State::kIdle;
    bad_news_ = true;
    message_ = L"The game could not be started (Windows error " + std::to_wstring(GetLastError()) +
               L").";
    return;
  }
  AllowSetForegroundWindow(process.dwProcessId);
  CloseHandle(process.hThread);
  game_ = process.hProcess;
  game_id_ = process.dwProcessId;
  game_started_ = GetTickCount64();
}

void Window::WatchGame() {
  if (!game_) {
    return;
  }
  DWORD code = 0;
  if (WaitForSingleObject(game_, 0) == WAIT_OBJECT_0) {
    GetExitCodeProcess(game_, &code);
    GameEnded(code);
    return;
  }
  if (state_ != State::kStarting) {
    return;
  }
  if (seen_ == 0) {
    struct Search {
      DWORD id;
      HWND found;
    } search{game_id_, nullptr};
    EnumWindows(
        [](HWND window, LPARAM l) -> BOOL {
          auto& wanted = *reinterpret_cast<Search*>(l);
          DWORD id = 0;
          GetWindowThreadProcessId(window, &id);
          if (id == wanted.id && IsWindowVisible(window)) {
            wanted.found = window;
            return FALSE;
          }
          return TRUE;
        },
        reinterpret_cast<LPARAM>(&search));
    if (search.found) {
      seen_ = Now();
    }
  } else if (Now() - seen_ > 0.6) {
    state_ = State::kPlaying;
    ShowWindow(window_, SW_HIDE);
  }
}

void Window::GameEnded(DWORD code) {
  CloseHandle(game_);
  game_ = nullptr;
  if (code == 0) {  // the player closed the game's window
    DestroyWindow(window_);
    return;
  }
  bad_news_ = code != kBackToLauncher;
  const ULONGLONG minutes = (GetTickCount64() - game_started_) / 60000;
  if (code == kElsewhere) {
    message_ = L"You were signed out: your Discord account signed in on another PC. Each PC needs its own.";
  } else if (bad_news_) {
    message_ = L"The game stopped by itself. The log is in the logs folder.";
  } else if (minutes >= 1) {
    message_ = L"Back in the clubhouse after " + std::to_wstring(minutes) +
               (minutes == 1 ? L" minute." : L" minutes.");
  } else {
    message_.clear();
  }
  state_ = State::kIdle;
  page_ = kHome;
  camera_ = from_ = 0;
  quit_focus_ = false;
  hover_ball_ = false;
  pad_held_ = 0xFFFF;  // buttons still held from the game count only after a release
  placed_ = Now();
  LoadSettings();
  ShowWindow(window_, SW_SHOW);
  SetForegroundWindow(window_);
}

// ---------------------------------------------------------------------------------------------------
// Input

void Window::GoTo(int page) {
  page = std::clamp<int>(page, kControls, kSettings);
  if (page == page_) {
    return;
  }
  from_ = camera_;
  page_ = page;
  moved_ = Now();
  quit_focus_ = false;
}

void Window::Key(WPARAM key, bool repeat) {
  if (state_ != State::kIdle) {
    return;
  }
  by_key_ = true;
  const bool settings = page_ == kSettings;
  switch (key) {
    case VK_ESCAPE:
    case VK_BACK:
      if (repeat) {
        return;
      }
      if (page_ != kHome) {
        GoTo(kHome);
      } else {
        quit_focus_ = !quit_focus_;
      }
      break;
    case VK_RETURN:
    case VK_SPACE:
      if (repeat) {
        return;
      }
      if (quit_focus_) {
        DestroyWindow(window_);
      } else if (settings) {
        if (row_ != kVolume) {
          SetRow(row_, (rows_[row_].value + 1) % static_cast<int>(rows_[row_].choices.size()));
        }
      } else if (page_ == kOnline) {
        const std::vector<Button> buttons = Buttons();
        if (button_ < static_cast<int>(buttons.size())) {
          (this->*buttons[button_].press)();
        }
      } else {
        Play();
      }
      break;
    case VK_LEFT:
    case 'A':
      settings ? Change(row_, -1) : repeat ? void() : GoTo(page_ - 1);
      break;
    case VK_RIGHT:
    case 'D':
      settings ? Change(row_, 1) : repeat ? void() : GoTo(page_ + 1);
      break;
    case VK_UP:
    case 'W':
      if (settings) {
        row_ = std::max(row_ - 1, 0);
      } else if (page_ == kOnline) {
        button_ = std::max(button_ - 1, 0);
      } else if (page_ == kHome) {
        quit_focus_ = true;
      }
      break;
    case VK_DOWN:
    case 'S':
      if (settings) {
        row_ = std::min(row_ + 1, kRows - 1);
      } else if (page_ == kOnline) {
        button_ = std::clamp(button_ + 1, 0, std::max(static_cast<int>(Buttons().size()) - 1, 0));
      }
      quit_focus_ = false;
      break;
    case VK_TAB:
      if (!repeat) {
        const int step = GetKeyState(VK_SHIFT) < 0 ? kPages - 1 : 1;
        GoTo((page_ - kControls + step) % kPages + kControls);
      }
      break;
    case VK_PRIOR:
    case VK_NEXT:
      if (!repeat) {
        GoTo(page_ + (key == VK_PRIOR ? -1 : 1));
      }
      break;
    default:
      break;
  }
}

void Window::PollPad() {
  const double now = Now();
  if (!pad_ && now < pad_scan_) {
    return;
  }
  pad_scan_ = now + 1;
  WORD held = 0;
  bool found = false;
  for (DWORD user = 0; user < 4; ++user) {
    XINPUT_STATE state{};
    if (XInputGetState(user, &state) != ERROR_SUCCESS) {
      continue;
    }
    found = true;
    held |= state.Gamepad.wButtons;
    const auto stick = [&](SHORT value, WORD low, WORD high) {
      held |= value < -20000 ? low : value > 20000 ? high : 0;
    };
    stick(state.Gamepad.sThumbLX, XINPUT_GAMEPAD_DPAD_LEFT, XINPUT_GAMEPAD_DPAD_RIGHT);
    stick(state.Gamepad.sThumbLY, XINPUT_GAMEPAD_DPAD_DOWN, XINPUT_GAMEPAD_DPAD_UP);
  }
  pad_ = found;
  if (GetForegroundWindow() != window_) {
    pad_held_ = 0xFFFF;
    return;
  }
  static constexpr std::pair<WORD, WPARAM> kKeys[] = {
      {XINPUT_GAMEPAD_DPAD_LEFT, VK_LEFT},      {XINPUT_GAMEPAD_DPAD_RIGHT, VK_RIGHT},
      {XINPUT_GAMEPAD_DPAD_UP, VK_UP},          {XINPUT_GAMEPAD_DPAD_DOWN, VK_DOWN},
      {XINPUT_GAMEPAD_A, VK_RETURN},            {XINPUT_GAMEPAD_START, VK_RETURN},
      {XINPUT_GAMEPAD_B, VK_ESCAPE},            {XINPUT_GAMEPAD_LEFT_SHOULDER, VK_PRIOR},
      {XINPUT_GAMEPAD_RIGHT_SHOULDER, VK_NEXT},
  };
  for (const auto& [button, key] : kKeys) {
    if (!(held & button)) {
      continue;
    }
    if (!(pad_held_ & button)) {
      pad_repeat_ = now + 0.4;
      Key(key, false);
    } else if (now > pad_repeat_ && key != VK_RETURN && key != VK_ESCAPE && pad_held_ != 0xFFFF) {
      pad_repeat_ = now + 0.1;
      Key(key, true);
    }
  }
  pad_held_ = pad_held_ == 0xFFFF && held ? 0xFFFF : held;
}

constexpr float kTabStep = 130;
D2D1_RECT_F TabBox(int page) {
  const float centre = kWidth / 2 + (static_cast<float>(page) + 0.5f) * kTabStep;
  return RectF(centre - 62, 20, centre + 62, 66);
}
D2D1_RECT_F ButtonBox(int button) {
  return RectF(212 + static_cast<float>(button) * 290, 336, 212 + static_cast<float>(button) * 290 + 268, 392);
}
constexpr D2D1_RECT_F kQuitBox{1186, 24, 1256, 62};
constexpr D2D1_RECT_F kMinimizeBox{1134, 24, 1176, 62};

bool Inside(const D2D1_RECT_F& box, float x, float y) {
  return x >= box.left && x < box.right && y >= box.top && y < box.bottom;
}

void Window::Hover(float x, float y) {
  hover_quit_ = Inside(kQuitBox, x, y);
  hover_minimize_ = Inside(kMinimizeBox, x, y);
  hover_tab_ = -9;
  for (int page = kControls; page <= kSettings; ++page) {
    if (Inside(TabBox(page), x, y)) {
      hover_tab_ = page;
    }
  }
  hover_ball_ = page_ == kHome && std::hypot(x - kBallSpot.x, y - kBallSpot.y) < kBall + 6;
  hover_row_ = hover_choice_ = hover_button_ = -1;
  if (page_ == kOnline) {
    for (int i = 0; i < static_cast<int>(Buttons().size()); ++i) {
      if (Inside(ButtonBox(i), x, y)) {
        hover_button_ = i;
      }
    }
  }
  if (page_ == kSettings) {
    const float ice = x + kWidth;
    const int row = static_cast<int>(std::floor((y - kRowTop) / kRowStep));
    if (row >= 0 && row < kRows && ice >= kRowLeft - 20 && ice < kValueLeft + kValueWidth + 20) {
      hover_row_ = row;
      const int count = static_cast<int>(rows_[row].choices.size());
      if (count && ice >= kValueLeft && ice < kValueLeft + kValueWidth) {
        hover_choice_ = static_cast<int>((ice - kValueLeft) / (kValueWidth / static_cast<float>(count)));
      }
    }
  }
}

void Window::DragVolume(float x) {
  const float share = (x + kWidth - kValueLeft - 14) / (kValueWidth - 98);
  rows_[kVolume].value = std::clamp(static_cast<int>(std::lround(share * 20)) * 5, 0, 100);
}

void Window::Click(float x, float y) {
  Hover(x, y);
  if (state_ != State::kIdle) {
    return;
  }
  by_key_ = false;
  if (hover_quit_) {
    DestroyWindow(window_);
  } else if (hover_minimize_) {
    ShowWindow(window_, SW_MINIMIZE);
  } else if (hover_tab_ != -9) {
    hover_tab_ == kHome && page_ == kHome ? Play() : GoTo(hover_tab_);
  } else if (hover_button_ >= 0) {
    button_ = hover_button_;
    (this->*Buttons()[button_].press)();
  } else if (hover_ball_) {
    Play();
  } else if (hover_row_ >= 0) {
    row_ = hover_row_;
    if (row_ == kVolume && x + kWidth >= kValueLeft) {
      dragging_ = true;
      SetCapture(window_);
      DragVolume(x);
    } else if (hover_choice_ >= 0) {
      SetRow(row_, hover_choice_);
    }
  }
}

LRESULT Window::On(UINT message, WPARAM w, LPARAM l) {
  const auto x = [&] { return static_cast<float>(GET_X_LPARAM(l)) / scale_; };
  const auto y = [&] { return static_cast<float>(GET_Y_LPARAM(l)) / scale_; };
  switch (message) {
    case WM_PAINT:
      Draw();
      ValidateRect(window_, nullptr);
      return 0;
    case WM_ERASEBKGND:
      return 1;
    case WM_KEYDOWN:
      Key(w, (l >> 30) & 1);
      return 0;
    case WM_MOUSEMOVE:
      if (dragging_) {
        DragVolume(x());
      } else {
        Hover(x(), y());
        TRACKMOUSEEVENT track{sizeof(track), TME_LEAVE, window_, 0};
        TrackMouseEvent(&track);
      }
      return 0;
    case WM_MOUSELEAVE:
      Hover(-1, -1);
      InvalidateRect(window_, nullptr, FALSE);
      return 0;
    case WM_LBUTTONDOWN:
    case WM_LBUTTONDBLCLK:
      Click(x(), y());
      return 0;
    case WM_LBUTTONUP:
      if (dragging_) {
        ReleaseCapture();
      }
      return 0;
    case WM_CAPTURECHANGED:
      if (dragging_) {
        dragging_ = false;
        StoreRow(kVolume);
        InvalidateRect(window_, nullptr, FALSE);
      }
      return 0;
    case WM_SETCURSOR:
      if (LOWORD(l) == HTCLIENT) {
        const bool hand = state_ == State::kIdle &&
                          ((hover_ball_ && have_game_) || hover_quit_ || hover_minimize_ ||
                           hover_tab_ != -9 || hover_button_ >= 0 || hover_choice_ >= 0 || hover_row_ == kVolume);
        SetCursor(LoadCursorW(nullptr, hand ? IDC_HAND : IDC_ARROW));
        return TRUE;
      }
      break;
    case kComeForward:
      if (game_ && state_ != State::kLeaving) {
        state_ = State::kLeaving;
        page_ = kHome;
        camera_ = from_ = 0;
        Draw();
        ShowWindow(window_, SW_SHOW);
        SetForegroundWindow(window_);
      }
      return 0;
    case WM_NCHITTEST: {
      POINT point{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
      ScreenToClient(window_, &point);
      const float px = static_cast<float>(point.x) / scale_, py = static_cast<float>(point.y) / scale_;
      bool button = Inside(kQuitBox, px, py) || Inside(kMinimizeBox, px, py);
      for (int page = kControls; page <= kSettings; ++page) {
        button = button || Inside(TabBox(page), px, py);
      }
      return py < kTop && !button ? HTCAPTION : HTCLIENT;
    }
    case WM_CLOSE:
      if (state_ == State::kIdle) {
        DestroyWindow(window_);
      }
      return 0;
    case WM_DESTROY:
      PostQuitMessage(0);
      return 0;
    default:
      break;
  }
  return DefWindowProcW(window_, message, w, l);
}

// ---------------------------------------------------------------------------------------------------
// Drawing

void Window::Text(const std::wstring& text, D2D1_RECT_F box, float size, UINT32 color, int align,
                  int weight, const wchar_t* font, float alpha) {
  auto& format = formats_[{static_cast<int>(size * 4), align, weight, font}];
  if (!format) {
    dwrite_->CreateTextFormat(font, nullptr, static_cast<DWRITE_FONT_WEIGHT>(weight),
                              DWRITE_FONT_STYLE_NORMAL,
                              DWRITE_FONT_STRETCH_NORMAL,
                              size, L"en-us", &format);
    format->SetTextAlignment(align == 1   ? DWRITE_TEXT_ALIGNMENT_CENTER
                             : align == 2 ? DWRITE_TEXT_ALIGNMENT_TRAILING
                                          : DWRITE_TEXT_ALIGNMENT_LEADING);
    format->SetParagraphAlignment(DWRITE_PARAGRAPH_ALIGNMENT_CENTER);
  }
  t_->DrawTextW(text.c_str(), static_cast<UINT32>(text.size()), format.Get(), box,
                Brush(color, alpha));
}

ComPtr<ID2D1LinearGradientBrush> Linear(ID2D1RenderTarget* t, D2D1_POINT_2F a, D2D1_POINT_2F b,
                                        std::vector<D2D1_GRADIENT_STOP> stops) {
  ComPtr<ID2D1GradientStopCollection> collection;
  ComPtr<ID2D1LinearGradientBrush> brush;
  t->CreateGradientStopCollection(stops.data(), static_cast<UINT32>(stops.size()), &collection);
  t->CreateLinearGradientBrush(D2D1::LinearGradientBrushProperties(a, b), collection.Get(), &brush);
  return brush;
}

ComPtr<ID2D1RadialGradientBrush> Radial(ID2D1RenderTarget* t, D2D1_POINT_2F c, float rx, float ry,
                                        std::vector<D2D1_GRADIENT_STOP> stops) {
  ComPtr<ID2D1GradientStopCollection> collection;
  ComPtr<ID2D1RadialGradientBrush> brush;
  t->CreateGradientStopCollection(stops.data(), static_cast<UINT32>(stops.size()), &collection);
  t->CreateRadialGradientBrush(D2D1::RadialGradientBrushProperties(c, Point2F(), rx, ry),
                               collection.Get(), &brush);
  return brush;
}

#include "launcher_draw.inc"

bool Window::Animating() const {
  const double now = Now();
  const float lift = hover_ball_ && state_ == State::kIdle ? 1.0f : 0.0f;
  return now - moved_ < 0.7 || state_ == State::kRoll || now - placed_ < 0.6 || now - ring_since_ < 0.35 ||
         (hover_ball_ && page_ == kHome && state_ == State::kIdle && motion_) || std::abs(lift_ - lift) > 0.01f;
}

void Window::Draw() {
  if (!target_ && !CreateTarget()) {
    return;
  }
  t_ = target_.Get();
  camera_ = from_ + (static_cast<float>(page_) - from_) * (motion_ ? Ease((Now() - moved_) / 0.65) : 1.0f);
  lift_ += ((hover_ball_ && have_game_ && state_ == State::kIdle ? 1.0f : 0.0f) - lift_) * (motion_ ? 0.22f : 1.0f);
  target_->BeginDraw();
  target_->SetTransform(Matrix3x2F::Scale(scale_, scale_));
  target_->SetTextAntialiasMode(D2D1_TEXT_ANTIALIAS_MODE_GRAYSCALE);
  const float shift = -(camera_ - kControls) * kWidth;
  target_->DrawBitmap(world_.Get(), RectF(shift, 0, shift + kWidth * kPages, kHeight));
  // Shade behind the tabs
  target_->FillRectangle(RectF(0, 0, kWidth, 130), Linear(target_.Get(), Point2F(0, 0), Point2F(0, 130),
                                                         {{0, ColorF(kNight, 0.85f)}, {0.55f, ColorF(kNight, 0.6f)}, {1, ColorF(kNight, 0)}})
                                                      .Get());
  if (camera_ > -0.99f && camera_ < 0.99f) {
    DrawPutt();
    DrawHome();
  }
  if (camera_ > 0.01f) {
    DrawSettings();
  }
  if (camera_ < -0.01f && camera_ > -1.99f) {
    DrawOnline();
  }
  if (camera_ < -1.01f) {
    DrawControls();
  }
  DrawNav();
  if (FAILED(target_->EndDraw()) || FAILED(chain_->Present(1, 0))) {
    target_.Reset();
  }
}

int Window::Run() {
  SetProcessDpiAwarenessContext(DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2);
  BOOL motion = TRUE;
  SystemParametersInfoW(SPI_GETCLIENTAREAANIMATION, 0, &motion, 0);
  motion_ = motion != 0;
  LoadSettings();
  if (FAILED(D2D1CreateFactory(D2D1_FACTORY_TYPE_SINGLE_THREADED, d2d_.GetAddressOf())) ||
      FAILED(DWriteCreateFactory(DWRITE_FACTORY_TYPE_SHARED, __uuidof(IDWriteFactory),
                                 reinterpret_cast<IUnknown**>(dwrite_.GetAddressOf())))) {
    return 1;
  }
  const HINSTANCE module = GetModuleHandleW(nullptr);
  WNDCLASSEXW type{.cbSize = sizeof(type)};
  type.lpfnWndProc = Entry;
  type.hInstance = module;
  type.hIcon = LoadIconW(module, MAKEINTRESOURCEW(1));
  type.hCursor = LoadCursorW(nullptr, IDC_ARROW);
  type.lpszClassName = kClass;
  RegisterClassExW(&type);

  RECT work;
  SystemParametersInfoW(SPI_GETWORKAREA, 0, &work, 0);
  const auto wide = static_cast<float>(work.right - work.left), high = static_cast<float>(work.bottom - work.top);
  scale_ = std::clamp(std::min(wide * 0.72f / kWidth, high * 0.72f / kHeight), 0.7f, 4.0f);
  const int width = static_cast<int>(kWidth * scale_), height = static_cast<int>(kHeight * scale_);
  window_ = CreateWindowExW(WS_EX_APPWINDOW, kClass, L"The Final Putt", WS_POPUP | WS_MINIMIZEBOX | WS_SYSMENU,
                            work.left + (static_cast<int>(wide) - width) / 2,
                            work.top + (static_cast<int>(high) - height) / 2, width, height, nullptr, nullptr,
                            module, nullptr);
  if (!window_) {
    return 1;
  }
  SetWindowLongPtrW(window_, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
  const DWM_WINDOW_CORNER_PREFERENCE round = DWMWCP_ROUND;
  DwmSetWindowAttribute(window_, DWMWA_WINDOW_CORNER_PREFERENCE, &round, sizeof(round));
  placed_ = Now() + 0.15;
  Draw();
  ShowWindow(window_, SW_SHOWNORMAL);
  SetForegroundWindow(window_);

  bool moving = true;
  for (;;) {
    MSG message;
    while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
      if (message.message == WM_QUIT) {
        return static_cast<int>(message.wParam);
      }
      TranslateMessage(&message);
      DispatchMessageW(&message);
      if (message.message >= WM_KEYFIRST && message.message <= WM_MOUSELAST) {
        InvalidateRect(window_, nullptr, FALSE);
      }
    }
    WatchGame();
    if (state_ == State::kIdle) {
      WatchAccount();
    }
    if (state_ == State::kPlaying) {
      MsgWaitForMultipleObjects(1, &game_, FALSE, INFINITE, QS_ALLINPUT);
      continue;
    }
    if (state_ == State::kRoll && Now() - state_since_ > (motion_ ? kRollTime + kDropTime : 0.0)) {
      StartGame();
    }
    if (state_ == State::kIdle && !IsIconic(window_)) {
      const auto before = std::tuple(page_, row_, button_, quit_focus_, rows_[row_].value, by_key_);
      const bool pad = pad_;
      PollPad();
      if (pad != pad_ || before != std::tuple(page_, row_, button_, quit_focus_, rows_[row_].value, by_key_)) {
        InvalidateRect(window_, nullptr, FALSE);
      }
    }
    if (Animating() && !IsIconic(window_)) {
      moving = true;
      Draw();  // waits for the screen's refresh
    } else {
      if (moving) {
        moving = false;
        InvalidateRect(window_, nullptr, FALSE);  // the last picture of an animation
      }
      MsgWaitForMultipleObjects(0, nullptr, FALSE, 30, QS_ALLINPUT);
    }
  }
}

HWND WaitingWindow() {
  wchar_t text[32];
  const DWORD length = GetEnvironmentVariableW(kWaitingVariable, text, 32);
  if (!length || length >= 32) {
    return nullptr;
  }
  const HWND window = reinterpret_cast<HWND>(static_cast<uintptr_t>(_wcstoui64(text, nullptr, 10)));
  wchar_t name[32];
  return GetClassNameW(window, name, 32) && std::wstring_view(name) == kClass ? window : nullptr;
}

}  // namespace

int Run(const std::vector<std::wstring>& arguments) {
  // One launcher at a time: a second start brings the first one forward.
  const HANDLE lock = CreateMutexW(nullptr, FALSE, L"Local\\FinalPuttLauncher");
  if (lock && GetLastError() == ERROR_ALREADY_EXISTS) {
    if (const HWND other = FindWindowW(kClass, nullptr); other && IsWindowVisible(other)) {
      ShowWindow(other, SW_RESTORE);
      SetForegroundWindow(other);
    }
    return 0;
  }
  return Window(arguments).Run();
}

bool IsWaiting() { return WaitingWindow() != nullptr; }

void CallForward() {
  if (const HWND window = WaitingWindow()) {
    DWORD id = 0;
    GetWindowThreadProcessId(window, &id);
    AllowSetForegroundWindow(id);  // the player is in this process's window now
    PostMessageW(window, kComeForward, 0, 0);
  }
}

void Start(const std::vector<std::wstring>& arguments) {
  std::wstring name(32768, L'\0');
  name.resize(GetModuleFileNameW(nullptr, name.data(), static_cast<DWORD>(name.size())));
  std::wstring line = L"\"" + name + L"\" --launcher";
  for (const std::wstring& argument : arguments) {
    line += L" \"" + argument + L"\"";
  }
  STARTUPINFOW startup{.cb = sizeof(startup)};
  PROCESS_INFORMATION process{};
  if (CreateProcessW(name.c_str(), line.data(), nullptr, nullptr, FALSE, 0, nullptr, nullptr, &startup, &process)) {
    AllowSetForegroundWindow(process.dwProcessId);
    CloseHandle(process.hThread);
    CloseHandle(process.hProcess);
  }
}

}  // namespace launcher
