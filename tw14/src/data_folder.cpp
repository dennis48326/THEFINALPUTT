#include "data_folder.h"

#include <windows.h>

#include <cstdlib>
#include <string>
#include <system_error>

namespace {

std::wstring Variable(const wchar_t* name) {
  std::wstring text(32768, L'\0');
  text.resize(GetEnvironmentVariableW(name, text.data(), static_cast<DWORD>(text.size())));
  return text;
}

}  // namespace

std::filesystem::path DataFolder() { return Variable(L"RECOMPLAUNCHER_DATA"); }

void SetDataFolder(const std::filesystem::path& folder) {
  std::error_code error;
  const std::filesystem::path full = std::filesystem::absolute(folder, error);
  // The key for playing online (live_link.c) has a folder of its own.
  const std::filesystem::path online = full / "online";
  std::filesystem::create_directories(online, error);
  _wputenv_s(L"RECOMPLAUNCHER_DATA", full.c_str());
  if (Variable(L"TW14_LIVE_KEY").empty()) {
    _wputenv_s(L"TW14_LIVE_KEY", (online / "tw14_online.key").c_str());
  }
}

bool IsFromRecompLauncher() { return Variable(L"RECOMPLAUNCHER") == L"1"; }
