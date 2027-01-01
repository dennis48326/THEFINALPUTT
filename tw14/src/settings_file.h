#pragma once

#include <filesystem>
#include <string>
#include <string_view>
#include <vector>

// tw14.toml, edited line by line so that comments and the settings the launcher does not show stay.
class SettingsFile {
 public:
  explicit SettingsFile(std::filesystem::path path);
  // `key` is the full name, such as "gpu.xenos.exact_write_invalidation". Strings come without quotes.
  std::string Get(std::string_view key, std::string_view fallback) const;
  void Set(std::string_view key, std::string_view value, bool quoted = false);
  bool Save() const;

 private:
  struct Place {
    int line = -1;     // the line of the key
    int section = -1;  // the last line of its section with content
  };
  Place Find(std::string_view key) const;

  std::filesystem::path path_;
  std::vector<std::string> lines_;
};
