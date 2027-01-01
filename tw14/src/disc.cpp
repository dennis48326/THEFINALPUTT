#include "disc.h"

#include <windows.h>

#include <iterator>
#include <string>
#include <system_error>

std::filesystem::path FindDisc() {
  static wchar_t name[32768];
  const DWORD length = GetModuleFileNameW(nullptr, name, static_cast<DWORD>(std::size(name)));
  std::filesystem::path folder = std::filesystem::path(name, name + length).parent_path();
  while (!folder.empty()) {
    std::error_code error;
    for (const auto& entry : std::filesystem::directory_iterator(folder, error)) {
      const std::wstring file = entry.path().filename().wstring();
      if (entry.path().extension() == L".iso" && file.starts_with(L"Tiger Woods")) {
        return entry.path();
      }
    }
    if (folder == folder.parent_path()) {
      break;
    }
    folder = folder.parent_path();
  }
  return {};
}
