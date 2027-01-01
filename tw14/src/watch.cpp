// Debug aid: logs the code that writes to a guest address, with a hardware watchpoint on every
// thread. WatchGuestWrite(base, address) arms it; the hits go to logs\watch.txt.

#include <windows.h>
#include <tlhelp32.h>

#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <thread>

#include "watch.h"

namespace {

std::atomic<unsigned char*> g_host{nullptr};
std::atomic<int> g_hits{0};
int g_most = 200;

// watch.txt beside the file named in TW14_WATCH_FILE.
const char* OutPath() {
  static const std::string path = [] {
    const char* const file = std::getenv("TW14_WATCH_FILE");
    const std::string name = file ? file : "";
    return name.substr(0, name.find_last_of("\\/") + 1) + "watch.txt";
  }();
  return path.c_str();
}

LONG CALLBACK OnTrap(EXCEPTION_POINTERS* info) {
  if (info->ExceptionRecord->ExceptionCode != EXCEPTION_SINGLE_STEP ||
      !(info->ContextRecord->Dr6 & 1)) {
    return EXCEPTION_CONTINUE_SEARCH;
  }
  info->ContextRecord->Dr6 = 0;
  const int hit = g_hits.fetch_add(1);
  if (hit < g_most) {
    if (std::FILE* file = std::fopen(OutPath(), "a")) {
      const auto module = reinterpret_cast<unsigned char*>(GetModuleHandleW(nullptr));
      const unsigned char* at = g_host.load();
      std::fprintf(file, "hit %d thread %lu value %02x%02x%02x%02x stack", hit,
                   GetCurrentThreadId(), at[0], at[1], at[2], at[3]);
      void* frames[24];
      const USHORT count = RtlCaptureStackBackTrace(0, 24, frames, nullptr);
      std::fprintf(file, " rip tw14.exe+0x%llx",
                   static_cast<unsigned long long>(info->ContextRecord->Rip -
                                                   reinterpret_cast<DWORD64>(module)));
      for (USHORT i = 0; i < count; ++i) {
        const auto offset = static_cast<unsigned char*>(frames[i]) - module;
        if (offset > 0 && offset < 0x8000000) {
          std::fprintf(file, " tw14.exe+0x%llx", static_cast<unsigned long long>(offset));
        }
      }
      std::fprintf(file, "\n");
      std::fclose(file);
    }
  }
  return EXCEPTION_CONTINUE_EXECUTION;
}

void ArmThreads() {
  HANDLE snapshot = CreateToolhelp32Snapshot(TH32CS_SNAPTHREAD, 0);
  THREADENTRY32 entry{.dwSize = sizeof(entry)};
  for (BOOL more = Thread32First(snapshot, &entry); more; more = Thread32Next(snapshot, &entry)) {
    if (entry.th32OwnerProcessID != GetCurrentProcessId() ||
        entry.th32ThreadID == GetCurrentThreadId()) {
      continue;
    }
    HANDLE thread = OpenThread(THREAD_ALL_ACCESS, FALSE, entry.th32ThreadID);
    if (!thread) {
      continue;
    }
    SuspendThread(thread);
    CONTEXT context{};
    context.ContextFlags = CONTEXT_DEBUG_REGISTERS;
    GetThreadContext(thread, &context);
    context.Dr0 = reinterpret_cast<DWORD64>(g_host.load());
    context.Dr7 = (context.Dr7 & ~0xF0003ull) | 1 | (0xDull << 16);  // a write of up to 4 bytes
    SetThreadContext(thread, &context);
    ResumeThread(thread);
    CloseHandle(thread);
  }
  CloseHandle(snapshot);
}

}  // namespace

// TW14_WATCH_FILE names a file with "<address hex> <most hits>"; a change in it arms the watchpoint. For tests.
void PollWatchFile(unsigned char* base) {
  static const char* const path = std::getenv("TW14_WATCH_FILE");
  static ULONGLONG next = 0;
  static unsigned last = 0;
  if (!path || GetTickCount64() < next) {
    return;
  }
  next = GetTickCount64() + 100;
  if (std::FILE* file = std::fopen(path, "r")) {
    unsigned address = 0;
    int most = 60;
    std::fscanf(file, "%x %d", &address, &most);
    std::fclose(file);
    if (address && address != last) {
      last = address;
      g_most = g_hits + most;
      WatchGuestWrite(base, address);
    }
  }
}

void WatchGuestWrite(unsigned char* base, unsigned address) {
  static const bool installed = AddVectoredExceptionHandler(1, OnTrap) != nullptr;
  static_cast<void>(installed);
  g_host = base + address;
  if (std::FILE* file = std::fopen(OutPath(), "a")) {
    std::fprintf(file, "watching %08X\n", address);
    std::fclose(file);
  }
  std::thread(ArmThreads).join();
}
