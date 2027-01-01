// Voice chat: the microphone and the speakers of this PC in the place of the console's headset.
//
// The game does the rest by itself (XHV): it finds out who talks, compresses, sends and mixes. It speaks to the headset in packets:
//   +0  259 while the headset has it, then 0      +12 bytes, a quarter of the sound's size while it is compressed
//   +4  bytes done                                +20 how it is compressed: 0 not, 1 G.726 (4 bits)
//   +8  the sound: 16 bits, one voice, high byte first; 16000 a second from the microphone, 8000 to be played (sub_82534B20 leaves
//       every second sample out)
// The game looks at +0 again and again; nothing has to be called. Here nothing is compressed: sub_82535488 is not run for what is to be
// played, and what the microphone gives is marked with 0.

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <memory>
#include <mutex>
#include <share.h>
#include <string>
#include <vector>

#include <windows.h>
#include <mmsystem.h>

#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>
#include <rex/settings_registry.h>
#include <rex/types.h>

#include "generated/default/tw14_funcs.h"
#include "online.h"

#pragma comment(lib, "winmm.lib")

namespace {

constexpr u32 kRate = 16000, kPlayRate = 8000, kPending = 259, kCancelled = 0xC0000120, kHeadset = 0x7E1E0001;
constexpr size_t kMostKept = kRate / 4;                    // samples; what is older than that is of no use

u32 Load(u8* base, u32 at) { return u32(base[at]) << 24 | u32(base[at + 1]) << 16 | u32(base[at + 2]) << 8 | base[at + 3]; }
void Store(u8* base, u32 at, u32 v) { for (int i = 0; i < 4; ++i) base[at + i] = u8(v >> (24 - 8 * i)); }

double Now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

enum class Mode { kOff, kListen, kTalk };
Mode GetMode() {
  static const Mode mode = [] {
    if (!online::IsUsed()) return Mode::kOff;
    const auto setting = REX_SETTINGS().Find("tw14.voice");
    const std::string text = setting ? std::string((*setting)->GetText()) : "listen";
    return text == "talk" ? Mode::kTalk : text == "off" ? Mode::kOff : Mode::kListen;
  }();
  return mode;
}

// Test hook: TW14_VOICE_TEST=<file> takes a tone for the microphone (TW14_VOICE_TONE in Hz, 0 = silence), plays nothing, and writes what
// was to be played into the file.
struct Test {
  std::FILE* out = nullptr;
  double tone = 0, made = 0;
  u64 at = 0;
  Test() {
    if (const char* name = std::getenv("TW14_VOICE_TEST")) out = _fsopen(name, "wb", _SH_DENYNO);
    if (const char* hz = std::getenv("TW14_VOICE_TONE")) tone = std::atof(hz);
  }
};
Test& GetTest() { static Test test; return test; }

class Headset {
 public:
  void Open() {
    std::lock_guard lock(lock_);
    if (open_) return;
    open_ = true;
    due_ = 0;
    // The game looks after its packets every 10 ms. Windows makes that 30 while the game's window is behind another one: not here.
    PROCESS_POWER_THROTTLING_STATE state{PROCESS_POWER_THROTTLING_CURRENT_VERSION, PROCESS_POWER_THROTTLING_IGNORE_TIMER_RESOLUTION, 0};
    SetProcessInformation(GetCurrentProcess(), ProcessPowerThrottling, &state, sizeof(state));
    if (GetTest().out) return;
    WAVEFORMATEX form{WAVE_FORMAT_PCM, 1, kRate, kRate * 2, 2, 16, 0};
    WAVEFORMATEX play{WAVE_FORMAT_PCM, 1, kPlayRate, kPlayRate * 2, 2, 16, 0};
    if (waveOutOpen(&out_, WAVE_MAPPER, &play, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) out_ = nullptr;
    if (GetMode() == Mode::kTalk) {
      if (waveInOpen(&in_, WAVE_MAPPER, &form, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) in_ = nullptr;
      if (in_) {
        for (Block& block : heard_) { Prepare(block, kRate / 50); waveInPrepareHeader(in_, &block.head, sizeof(block.head)); waveInAddBuffer(in_, &block.head, sizeof(block.head)); }
        waveInStart(in_);
      }
    }
    REXLOG_INFO("Voice chat: {}, speakers {}, microphone {}", GetMode() == Mode::kTalk ? "talk" : "listen",
                    out_ ? "open" : "not there", in_ ? "open" : GetMode() == Mode::kTalk ? "not there" : "not used");
  }

  void Close(u8* base) {
    std::lock_guard lock(lock_);
    if (!open_) return;
    open_ = false;
    for (std::deque<Packet>* all : {&play_, &record_}) {
      for (const Packet& p : *all) Store(base, p.at, kCancelled);
      all->clear();
    }
    if (in_) {
      waveInReset(in_);
      for (Block& block : heard_) waveInUnprepareHeader(in_, &block.head, sizeof(block.head));
      waveInClose(in_);
      in_ = nullptr;
    }
    if (out_) {
      waveOutReset(out_);
      for (auto& block : said_) waveOutUnprepareHeader(out_, &block->head, sizeof(block->head));
      said_.clear();
      waveOutClose(out_);
      out_ = nullptr;
    }
    microphone_.clear();
  }

  // The game gives a packet: sound to be played, or an empty one for the microphone.
  void Give(u8* base, bool from_microphone, u32 at) {
    std::lock_guard lock(lock_);
    const u32 bytes = Load(base, at + 12) * 4;
    if (!open_) { Store(base, at, kCancelled); return; }
    Store(base, at, kPending);
    if (from_microphone) { record_.push_back({at, bytes, 0}); return; }
    std::vector<i16> sound(bytes / 2);
    const u32 from = Load(base, at + 8);
    for (size_t i = 0; i < sound.size(); ++i) sound[i] = i16(base[from + 2 * i] << 8 | base[from + 2 * i + 1]);
    const double now = Now();
    due_ = std::max(due_, now) + double(sound.size()) / kPlayRate;
    // Back when it has been played, not earlier: the game takes having nothing out for the end of the sound and starts anew.
    play_.push_back({at, bytes, due_});
    if (std::FILE* f = GetTest().out) { std::fwrite(sound.data(), 2, sound.size(), f); std::fflush(f); }
    if (out_) Say(std::move(sound));
  }

  // Gives the finished packets back.
  void Run(u8* base) {
    std::lock_guard lock(lock_);
    if (!open_) return;
    const double now = Now();
    while (!play_.empty() && play_.front().when <= now) {
      const Packet p = play_.front();
      play_.pop_front();
      Store(base, p.at + 4, p.bytes / 4);
      Store(base, p.at, 0);
    }
    Listen(now);
    while (!record_.empty() && microphone_.size() * 2 >= record_.front().bytes) {
      const Packet p = record_.front();
      record_.pop_front();
      const u32 to = Load(base, p.at + 8);
      for (u32 i = 0; i < p.bytes / 2; ++i) { base[to + 2 * i] = u8(microphone_[i] >> 8); base[to + 2 * i + 1] = u8(microphone_[i]); }
      microphone_.erase(microphone_.begin(), microphone_.begin() + p.bytes / 2);
      Store(base, p.at + 4, p.bytes);
      Store(base, p.at + 12, p.bytes);
      Store(base, p.at + 20, 0);
      Store(base, p.at, 0);
    }
  }

 private:
  struct Packet { u32 at, bytes; double when; };
  struct Block { WAVEHDR head{}; std::vector<i16> sound; };

  static void Prepare(Block& block, size_t samples) {
    if (samples) block.sound.assign(samples, 0);
    block.head = {};
    block.head.lpData = reinterpret_cast<LPSTR>(block.sound.data());
    block.head.dwBufferLength = DWORD(block.sound.size() * 2);
  }

  void Say(std::vector<i16> sound) {
    while (!said_.empty() && said_.front()->head.dwFlags & WHDR_DONE) {
      waveOutUnprepareHeader(out_, &said_.front()->head, sizeof(WAVEHDR));
      said_.pop_front();
    }
    if (said_.size() > 25) return;                         // half a second behind: leaves some out
    auto block = std::make_unique<Block>();
    if (said_.empty()) sound.insert(sound.begin(), kPlayRate / 25, 0);        // a start with a little in hand
    block->sound = std::move(sound);
    Prepare(*block, 0);
    waveOutPrepareHeader(out_, &block->head, sizeof(block->head));
    waveOutWrite(out_, &block->head, sizeof(block->head));
    said_.push_back(std::move(block));
  }

  void Listen(double now) {
    if (Test& test = GetTest(); test.out) {
      if (!test.made || now - test.made > 0.25) test.made = now;
      for (; test.made < now; test.made += 1.0 / kRate) microphone_.push_back(test.tone > 0 ? i16(8000 * std::sin(6.283185307 * test.tone * double(test.at++) / kRate)) : i16(0));
    } else if (in_) {
      for (size_t n = 0; n < std::size(heard_); ++n) {
        Block& block = heard_[next_];
        if (!(block.head.dwFlags & WHDR_DONE)) break;
        microphone_.insert(microphone_.end(), block.sound.begin(), block.sound.begin() + block.head.dwBytesRecorded / 2);
        block.head.dwFlags &= ~DWORD(WHDR_DONE);
        block.head.dwBytesRecorded = 0;
        waveInAddBuffer(in_, &block.head, sizeof(block.head));
        next_ = (next_ + 1) % std::size(heard_);
      }
    }
    if (microphone_.size() > kMostKept) microphone_.erase(microphone_.begin(), microphone_.end() - kMostKept);
  }

  std::mutex lock_;
  bool open_ = false;
  HWAVEIN in_ = nullptr;
  HWAVEOUT out_ = nullptr;
  Block heard_[8];
  size_t next_ = 0;
  std::deque<std::unique_ptr<Block>> said_;
  std::deque<Packet> play_, record_;
  std::deque<i16> microphone_;
  double due_ = 0;
};
Headset& GetHeadset() { static Headset headset; return headset; }

}  // namespace

// XamVoiceCreate(controller, 15, where the headset's handle goes)
REX_HOOK_RAW(__imp__XamVoiceCreate) {
  const bool there = ctx.r3.u32 == 0 && GetMode() != Mode::kOff;
  if (ctx.r5.u32) Store(base, ctx.r5.u32, there ? kHeadset : 0);
  if (there) GetHeadset().Open();
  ctx.r3.s64 = there ? 0 : i32(0x80070005);                // (no access)
}
REX_HOOK_RAW(__imp__XamVoiceClose) {
  if (ctx.r3.u32 == kHeadset) GetHeadset().Close(base);
  ctx.r3.s64 = 0;
}
// The game asks this every time it is about to look at its packets.
REX_HOOK_RAW(__imp__XamVoiceHeadsetPresent) {
  const bool there = ctx.r3.u32 == kHeadset;
  if (there) GetHeadset().Run(base);
  ctx.r3.s64 = there;
}
REX_HOOK_RAW(__imp__XamVoiceIsActiveProcess) { ctx.r3.s64 = GetMode() != Mode::kOff; }
// XamVoiceSubmitPacket(headset, 0 to play or 1 from the microphone, packet)
REX_HOOK_RAW(__imp__XamVoiceSubmitPacket) {
  if (ctx.r3.u32 != kHeadset) { ctx.r3.s64 = i32(0x80070057); return; }
  GetHeadset().Give(base, ctx.r4.u32 != 0, ctx.r5.u32);
  ctx.r3.s64 = 0;
}

// Compresses (0) or unpacks (1) in the headset's way. What is to be played stays as it is.
REX_EXTERN(__imp__sub_82535488);
REX_HOOK_RAW(sub_82535488) {
  if (ctx.r3.u32 != 0) __imp__sub_82535488(ctx, base);
}
