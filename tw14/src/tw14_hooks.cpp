// Tiger Woods PGA TOUR 14 - hooks into the recompiled code

#include <vector>
#include <algorithm>
#include <atomic>
#include <bit>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <share.h>
#include <string>

#include <windows.h>

#include <SDL3/SDL_events.h>
#include <SDL3/SDL_video.h>

#include <rex/readback_hints.h>
#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>
#include <rex/settings_registry.h>
#include <rex/types.h>
#include <rex/xam/live.h>

#include "generated/default/tw14_funcs.h"
#include "online.h"
#include "saves.h"
#include "watch.h"

namespace {

// The console's XINPUT_STATE.
struct XInputState {
  rex::be_u32 packet;
  rex::be_u16 buttons;
  u8 left_trigger;
  u8 right_trigger;
  rex::be_i16 left_x, left_y, right_x, right_y;
};
static_assert(sizeof(XInputState) == 16);

// Test hook: an Escape press in the window library's event queue, for tests while no window can be
// the active one.
void PushEscape() {
  const HMODULE sdl = GetModuleHandleW(L"SDL3rd.dll");
  const auto windows = reinterpret_cast<decltype(&SDL_GetWindows)>(GetProcAddress(sdl, "SDL_GetWindows"));
  const auto id = reinterpret_cast<decltype(&SDL_GetWindowID)>(GetProcAddress(sdl, "SDL_GetWindowID"));
  const auto push = reinterpret_cast<decltype(&SDL_PushEvent)>(GetProcAddress(sdl, "SDL_PushEvent"));
  int count = 0;
  SDL_Window** list = windows ? windows(&count) : nullptr;
  if (!list || !count || !id || !push) {
    return;
  }
  for (const bool down : {true, false}) {
    SDL_Event event{};
    event.key.type = down ? SDL_EVENT_KEY_DOWN : SDL_EVENT_KEY_UP;
    event.key.windowID = id(list[0]);
    event.key.scancode = SDL_SCANCODE_ESCAPE;
    event.key.key = SDLK_ESCAPE;
    event.key.down = down;
    push(&event);
  }
}

// Test hook: with TW14_PAD_FILE set, the controller file of tools/game.ps1 is
// watched for an eighth number: 1 presses Escape. The rest of it is REX_TEST_PAD_FILE's, in the SDK.
void MergeTestPad(u32 user, XInputState* state) {
  static const char* const path = std::getenv("TW14_PAD_FILE");
  if (!path || user != 0 || !state) {
    return;
  }
  struct Pad {
    unsigned buttons = 0;
    int stick[4] = {};
    int trigger[2] = {};
  };
  PollWatchFile(const_cast<u8*>(rex::ppc::detail::GetInnermostDetourFrame()->base));
  static std::mutex lock;
  static std::chrono::steady_clock::time_point next;
  const std::scoped_lock guard(lock);
  const auto now = std::chrono::steady_clock::now();
  if (now >= next) {
    next = now + std::chrono::milliseconds(8);
    if (std::FILE* file = std::fopen(path, "r")) {
      Pad read;
      int escape = 0;
      static int escaped = 0;
      if (std::fscanf(file, "%x %d %d %d %d %d %d %d", &read.buttons, &read.stick[0],
                      &read.stick[1], &read.stick[2], &read.stick[3], &read.trigger[0],
                      &read.trigger[1], &escape) >= 7) {
        if (escape && !escaped) {
          PushEscape();
        }
        escaped = escape;
      }
      std::fclose(file);
    }
  }
}

// A word of the game's memory, for use inside a hook. The memory is usually at 0x100000000, but
// elsewhere when Windows has something there already, so take its place from the running hook.
void WriteGuest(u32 address, u32 value) {
  u8* const base = rex::ppc::detail::GetInnermostDetourFrame()->base;
  *reinterpret_cast<volatile unsigned long*>(base + address) = _byteswap_ulong(value);
}

u32 ReadGuest(u32 address) {
  const u8* const base = rex::ppc::detail::GetInnermostDetourFrame()->base;
  return _byteswap_ulong(*reinterpret_cast<const volatile unsigned long*>(base + address));
}

}  // namespace

// XInputGetState (user, flags, state)
REX_DETOUR(sub_82542558, u32, (u32 user, u32 flags, XInputState* state)) {
  const u32 result = original(user, flags, state);
  if (result == 0 && (flags & 1)) {
    MergeTestPad(user & 0xFF, state);
  }
  return result;
}

// Sets the frame rate: 30 waits for every second screen refresh, 60 for every one. The game asks for
// 60 in the menus and 30 on a course (sub_8318F328, sub_8318F3F0). tw14.frame_rate = 60 gives a course 60
// too. What the game steps by the picture instead of by time is put right further down (RunsAt60):
// the backswing and all body animations.
static std::atomic<bool> g_made_for_30 = false;  // the game asked for 30 here, so its fixed steps mean 1/30 s

REX_DETOUR(sub_83189228, void, (u32 rate)) {
  const u32 asked = rate;
  g_made_for_30 = asked == 30;
  if (rate == 30) {
    const auto setting = REX_SETTINGS().Find("tw14.frame_rate");
    if (setting && (*setting)->GetText() == "60") {
      rate = 60;
    }
  }
  REXLOG_INFO("Frame rate {} (asked {})", rate, asked);
  original(rate);
}

// One sound update. It adds commands to a 256 KB queue that the mixer thread empties every 10 ms,
// and nothing checks the queue's end. When a hole ends the game stops all sounds and repeats this
// update without a pause until they are gone (sub_83364548). A PC repeats it so often that 10 ms of
// commands ran past the queue into the mixer's own data: a crash at every hole change. So wait for
// the mixer once much is queued; normal play stays under 64 KB.
REX_DETOUR(sub_83364370, void, (u32 update)) {
  constexpr u32 kSoundSystem = 0x834E0218;  // holds the sound system object's address
  constexpr u32 kQueued = 232;              // in the object: bytes of commands queued
  constexpr u32 kEnough = 64 * 1024;
  if (const u32 system = ReadGuest(kSoundSystem)) {
    for (int ms = 0; ms < 100 && ReadGuest(system + kQueued) > kEnough; ++ms) {
      Sleep(1);
    }
  }
  original(update);
}

// The library calls that open and close a save, so that leaving the game can wait for one.
static std::atomic<int> g_open_saves{0};

bool IsSaveOpen() { return g_open_saves.load() > 0; }

// XContentCreateEx: 0 is done, 997 goes on in the background
REX_EXTERN(__imp__sub_8254B620);
REX_HOOK_RAW(sub_8254B620) {
  __imp__sub_8254B620(ctx, base);
  if (ctx.r3.u32 == 0 || ctx.r3.u32 == 997) {
    REXLOG_DEBUG("Save opened ({})", ++g_open_saves);
  }
}

// XContentClose
REX_EXTERN(__imp__sub_8254B6B0);
REX_HOOK_RAW(sub_8254B6B0) {
  __imp__sub_8254B6B0(ctx, base);
  int open = g_open_saves.load();
  while (open > 0 && !g_open_saves.compare_exchange_weak(open, open - 1)) {
  }
  REXLOG_DEBUG("Save closed ({})", open);
}

// The spring that carries the club to where the stick wants it (Swing.Position.Request, both halves of a
// swing). The game moves it 10 steps of 1/600 s in every frame and never looks at the time, so at 60
// frames per second the swing took half as long. At 60 this takes the steps of the time that has
// passed, 300 a second as at 30.
//   +8 wanted place, +12 place, +16 power, +20 force, +24 speed, +28 drag, +32 and +36 what stays
static float LoadFloat(const u8* base, u32 address) {
  return std::bit_cast<float>(_byteswap_ulong(*reinterpret_cast<const unsigned long*>(base + address)));
}

static void StoreFloat(u8* base, u32 address, float value) {
  *reinterpret_cast<unsigned long*>(base + address) = _byteswap_ulong(std::bit_cast<unsigned long>(value));
}

// A course at 60. sub_83189228 stored a new picture at every screen refresh (1) or every second one (2).
// Not the menus: they run at 60 on the console too.
static bool RunsAt60(u8* base) {
  if (!g_made_for_30) {
    return false;
  }
  const u32 render = REX_LOAD_U32(0x8364AAC0);
  const u32 device = render ? REX_LOAD_U32(render + 8) : 0;
  return device && REX_LOAD_U32(device + 3552) == 1;
}

REX_EXTERN(__imp__sub_832932E8);
REX_HOOK_RAW(sub_832932E8) {
  if (!RunsAt60(base)) {
    __imp__sub_832932E8(ctx, base);
    return;
  }
  const u32 spring = ctx.r3.u32;
  sub_832897B8(ctx, base);  // is the swing being cancelled?
  if (ctx.r3.u32 & 0xFF) {
    StoreFloat(base, spring + 8, 0);
  }
  static float rest = 0;
  rest = std::min(rest + LoadFloat(base, 0x83696304) * 300, 10.5f);  // the game's frame time
  float place = LoadFloat(base, spring + 12), speed = LoadFloat(base, spring + 24), drag = LoadFloat(base, spring + 28);
  const float wanted = LoadFloat(base, spring + 8), power = LoadFloat(base, spring + 16);
  const float force = LoadFloat(base, spring + 20), keep_drag = LoadFloat(base, spring + 32);
  const float keep_speed = LoadFloat(base, spring + 36);
  for (; rest >= 1; rest -= 1) {
    place += speed * (1.0f / 600);
    const float way = wanted - place;
    const float push = force * std::copysign(std::pow(std::abs(way), power), way);
    drag = (drag + push) * keep_drag;
    speed = (speed + push - drag) * keep_speed;
  }
  StoreFloat(base, spring + 12, place);
  StoreFloat(base, spring + 24, speed);
  StoreFloat(base, spring + 28, drag);
  if (const u32 golfer = REX_LOAD_U32(spring + 4)) {
    ctx.r3.u64 = golfer;
    REX_CALL_INDIRECT_FUNC(REX_LOAD_U32(REX_LOAD_U32(golfer) + 4));
    if (ctx.r3.u32) {
      ctx.r4.u64 = 0x822C7068;  // "Swing.Position.Request"
      ctx.f1.f64 = place;
      sub_8339A3E0(ctx, base);
    }
  }
  ctx.f1.f64 = place;
}

// The step of all body animations. The animation files hold it as a fixed 2 (sixtieths of a second a
// picture), right only at 30 frames per second; this puts it in an animation job (+24). At 60 it takes the
// time that has passed instead. A frame close to 1/60 s counts as exactly that, so motion stays even.
REX_EXTERN(__imp__sub_82BBD5C8);
REX_HOOK_RAW(sub_82BBD5C8) {
  const u32 job = ctx.r3.u32;
  __imp__sub_82BBD5C8(ctx, base);
  if (RunsAt60(base)) {
    float pictures = LoadFloat(base, 0x83696304) * 30;  // the game's frame time
    if (std::abs(pictures - 0.5f) < 0.1f) {
      pictures = 0.5f;
    }
    StoreFloat(base, job + 24, LoadFloat(base, job + 24) * std::clamp(pictures, 0.0f, 2.0f));
  }
}

// Test hook: with TW14_GAME_LOG set, the messages of EA's online code go to that file. The calls are
// (logger, level, printf format, ...).
REX_EXTERN(__imp__sub_82A117A0);
REX_HOOK_RAW(sub_82A117A0) {
  static FILE* const out = [] {
    const char* const path = std::getenv("TW14_GAME_LOG");
    return path ? _fsopen(path, "wb", _SH_DENYNO) : nullptr;
  }();
  if (out) {
    u64 arguments[24] = {ctx.r6.u64, ctx.r7.u64, ctx.r8.u64, ctx.r9.u64, ctx.r10.u64};
    for (int i = 5; i < 24; ++i) {
      arguments[i] = REX_LOAD_U64(ctx.r1.u32 + 40 + 8 * i);
    }
    std::string line;
    const char* f = reinterpret_cast<const char*>(base + ctx.r5.u32);
    for (int next = 0; *f && line.size() < 4000; ++f) {
      if (*f != '%' || f[1] == '%') {
        line += *f;
        f += *f == '%';
        continue;
      }
      std::string spec = "%";
      bool wide = false;
      for (++f; *f && std::strchr("0123456789.-+ #lhIL*", *f); ++f) {
        if (*f == 'l' && f[1] == 'l') {
          wide = true;
        } else if (*f == 'I') {
          wide = true;
          f += 2;
          continue;
        }
        if (!std::strchr("lhL", *f)) {
          spec += *f;
        }
      }
      if (!*f) {
        break;
      }
      const u64 value = next < 24 ? arguments[next++] : 0;
      char text[1024] = "?";
      if (*f == 's') {
        const u32 at = static_cast<u32>(value);
        std::snprintf(text, sizeof text, "%.900s", at < 0x10000 ? "(null)" : reinterpret_cast<const char*>(base + at));
      } else if (std::strchr("eEfgG", *f)) {
        std::snprintf(text, sizeof text, (spec + *f).c_str(), std::bit_cast<double>(value));
      } else if (std::strchr("diuxXcp", *f)) {
        const char kind = *f == 'p' ? 'x' : *f;
        std::snprintf(text, sizeof text, (spec + (wide ? "ll" : "") + kind).c_str(),
                      wide ? value : static_cast<u64>(static_cast<u32>(value)));
      }
      line += text;
    }
    static std::mutex lock;
    const std::scoped_lock guard(lock);
    std::fprintf(out, "%8lu %d %s\n", GetTickCount(), ctx.r4.s32, line.c_str());
    std::fflush(out);
  }
  __imp__sub_82A117A0(ctx, base);
}

// EA's network settings. +60 picks how it reaches EA's servers: 2 is "-nosecure", plain connections by
// name, and not through a gateway of Xbox Live, which nothing answers for any more.
REX_EXTERN(__imp__sub_82A24930);
REX_HOOK_RAW(sub_82A24930) {
  if (online::IsUsed()) {
    REX_STORE_U32(ctx.r3.u32 + 60, 2);
  }
  __imp__sub_82A24930(ctx, base);
}

// Turns the settings of a match (Online > Create Session and the others) into what the game's session manager is asked
// for: (session manager, settings, request). The word at 4 of the request is how the players are connected. EA's
// setting is 1: each match on a server of EA's that only passed the players' packets on. The game can do without: 2 is each player to
// each other. The server that stands in for Live carries those connections.
REX_DETOUR(sub_82A5CB88, void, (u32 manager, u32 settings, u32 request)) {
  original(manager, settings, request);
  if (request && (ReadGuest(request + 4) == 1 || ReadGuest(request + 4) == 4)) {
    WriteGuest(request + 4, 2);
  }
}

// What EA's server did in a match: it was the one connection of each game, and passed on to the others what came. The game
// still asks for that connection ('gsrv') wherever it plays, so it gets the ones to the other players in its place: the first of them
// stands for all, sending on it sends to everybody, and receiving takes what anybody sent. The packets themselves say whose they are.
namespace {

constexpr u32 kServerClient = 0x67737276;  // 'gsrv', for ConnApiStatus: copies a client of 200 bytes
constexpr u32 kClients = 908;              // in the connection API's state: how many, room for how many, then the clients
constexpr u32 kClientBytes = 200;
constexpr u32 kClientLink = 176;           // in a client: the connection's packet layer (NetGameLink), 0 for the player himself
constexpr u32 kPlayCode = 0x83000000;      // the playing part of the game is from here on, its online services are before it

std::atomic<u32> g_connections{0};

std::vector<u32> Links() {
  std::vector<u32> links;
  const u32 connections = g_connections;
  if (connections) {
    const u32 most = std::min(ReadGuest(connections + kClients + 4), 32u);
    for (u32 i = 0; i < most; ++i) {
      if (const u32 link = ReadGuest(connections + kClients + 8 + i * kClientBytes + kClientLink)) {
        links.push_back(link);
      }
    }
  }
  return links;
}

bool IsFromPlayCode() { return static_cast<u32>(rex::ppc::detail::GetInnermostDetourFrame()->entry_lr) >= kPlayCode; }

}  // namespace

// ConnApiStatus(state, what, buffer, its size)
REX_DETOUR(sub_82432118, u32, (u32 state, u32 what, u32 buffer, u32 bytes)) {
  const u32 result = original(state, what, buffer, bytes);
  if (what == kServerClient && buffer && bytes >= kClientBytes && IsFromPlayCode() && !ReadGuest(buffer + kClientLink)) {
    g_connections = state;
    if (const auto links = Links(); !links.empty()) {
      WriteGuest(buffer + kClientLink, links[0]);
    }
  }
  return result;
}

// NetGameLinkSend(link, packets, count)
REX_DETOUR(sub_824341D8, u32, (u32 link, u32 packets, u32 count)) {
  const bool to_all = IsFromPlayCode();
  const u32 result = original(link, packets, count);
  if (to_all && static_cast<i32>(result) > 0) {
    if (const auto links = Links(); !links.empty() && links[0] == link) {
      for (size_t i = 1; i < links.size(); ++i) {
        original(links[i], packets, count);
      }
    }
  }
  return result;
}

// NetGameLinkRecv(link, packet, count, distributed)
REX_DETOUR(sub_824343D0, u32, (u32 link, u32 packet, u32 count, u32 distributed)) {
  const bool from_all = IsFromPlayCode();
  u32 result = original(link, packet, count, distributed);
  if (from_all && static_cast<i32>(result) <= 0) {
    if (const auto links = Links(); !links.empty() && links[0] == link) {
      for (size_t i = 1; i < links.size() && static_cast<i32>(result) <= 0; ++i) {
        result = original(links[i], packet, count, distributed);
      }
    }
  }
  return result;
}

// The messages to one other player (golfer, ready or not, chat) went over the server's connection too: (his connection
// object) returns the packet layer. Here it is his own.
REX_IMPORT(sub_82A3AEC0, ClientOf, u32(u32));

REX_DETOUR(sub_82A18F08, u32, (u32 connection)) {
  if (const u32 link = original(connection)) {
    return link;
  }
  const u32 client = ClientOf(connection);
  return client ? ReadGuest(client + kClientLink) : 0;
}

// XInviteSend(user, count, xuids, text, overlapped): the game's own invitations. The original sends them through a service of Xbox Live's.
REX_HOOK_RAW(sub_8253C670) {
  constexpr u32 kDone = 0, kPending = 997, kFailed = 1627;
  const u32 count = std::min(ctx.r4.u32, 100u), xuids = ctx.r5.u32, overlapped = ctx.r7.u32;
  bool sent = false;
  for (u32 i = 0; i < count; ++i) sent |= rex::xam::InviteToSession(__builtin_bswap64(*reinterpret_cast<const u64*>(base + xuids + i * 8)));
  // (the caller clears the overlapped before: that is a success)
  ctx.r3.u64 = !sent ? kFailed : overlapped ? kPending : kDone;
}

// The grass manager draws a map of where grass grows around the player and lets the CPU read the
// second one (sub_830FDC10) in the picture after the last drawing. It then keeps that copy until the
// player moves on. "once" left out all but the first of drawings in a row, so the grass was cut off
// along the edges of an older map: holes where the rough meets the fairway.
REX_EXTERN(__imp__sub_83115D60);
REX_HOOK_RAW(sub_83115D60) {
  rex::gpu::ReadbackHints hints;
  const auto fill = [&](u32 list, u32* out) {
    const u32 end = REX_LOAD_U32(list + 4);
    for (u32 at = REX_LOAD_U32(list), n = 0; at < end && n < rex::gpu::ReadbackHints::kCount / 2; at += 4) {
      const u32 texture = REX_LOAD_U32(at);
      const u32 object = texture ? REX_LOAD_U32(texture + 48) : 0;
      if (!object) continue;
      const u32 address = REX_LOAD_U32(object + 32) & ~0xFFFu;
      out[n++] = (address & 0x1FFFF000u) + (address >= 0xE0000000u ? 0x1000u : 0u);
    }
  };
  // After each step to another cell the same map is drawn a second time, and the CPU doesn't read that.
  // Each read costs about one picture. Same test as in sub_830FDC10.
  const u32 self = ctx.r3.u32;
  const bool read = !REX_LOAD_U8(self + 297) || REX_LOAD_U8(self + 296) ||
                    REX_LOAD_U32(self + 180) != REX_LOAD_U32(self + 324) ||
                    REX_LOAD_U32(self + 184) != REX_LOAD_U32(self + 328);
  // mProcessedDensityHeightMaps. mDensityMaps (+244) are only for the GPU.
  fill(self + 268, read ? hints.always : hints.never);
  fill(self + 244, hints.never + rex::gpu::ReadbackHints::kCount / 2);
  rex::gpu::SetReadbackHints(hints);
  __imp__sub_83115D60(ctx, base);
}

// The grass manager's end: its textures' memory goes to others.
REX_EXTERN(__imp__sub_8311D990);
REX_HOOK_RAW(sub_8311D990) {
  rex::gpu::SetReadbackHints({});
  __imp__sub_8311D990(ctx, base);
}
