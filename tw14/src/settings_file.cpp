#include "settings_file.h"

#include <windows.h>

#include <fstream>

namespace {

std::string_view Trim(std::string_view text) {
  const size_t first = text.find_first_not_of(" \t\r");
  if (first == std::string_view::npos) {
    return {};
  }
  return text.substr(first, text.find_last_not_of(" \t\r") - first + 1);
}

}  // namespace

SettingsFile::SettingsFile(std::filesystem::path path) : path_(std::move(path)) {
  std::ifstream file(path_);
  for (std::string line; std::getline(file, line);) {
    if (!line.empty() && line.back() == '\r') {
      line.pop_back();
    }
    lines_.push_back(line);
  }
}

SettingsFile::Place SettingsFile::Find(std::string_view key) const {
  const size_t dot = key.rfind('.');
  const std::string_view section = key.substr(0, dot);
  const std::string_view name = key.substr(dot + 1);
  Place place;
  std::string current;
  for (int i = 0; i < static_cast<int>(lines_.size()); ++i) {
    const std::string_view line = Trim(lines_[i]);
    if (line.starts_with('[')) {
      current = Trim(line.substr(1, line.find(']') - 1));
    }
    if (current == section && !line.empty()) {
      place.section = i;
    }
    if (line.empty() || line[0] == '#' || line[0] == '[') {
      continue;
    }
    const size_t equals = line.find('=');
    if (equals == std::string_view::npos) {
      continue;
    }
    const std::string_view left = Trim(line.substr(0, equals));
    if ((current == section && left == name) || (current.empty() && left == key)) {
      place.line = i;
      return place;
    }
  }
  return place;
}

std::string SettingsFile::Get(std::string_view key, std::string_view fallback) const {
  const Place place = Find(key);
  if (place.line < 0) {
    return std::string(fallback);
  }
  const std::string_view line = lines_[place.line];
  std::string_view value = Trim(line.substr(line.find('=') + 1));
  if (!value.empty() && (value[0] == '"' || value[0] == '\'')) {
    return std::string(value.substr(1, value.find(value[0], 1) - 1));
  }
  return std::string(Trim(value.substr(0, value.find('#'))));
}

void SettingsFile::Set(std::string_view key, std::string_view value, bool quoted) {
  const std::string text =
      quoted ? std::string("\"").append(value).append("\"") : std::string(value);
  const Place place = Find(key);
  const size_t dot = key.rfind('.');
  if (place.line >= 0) {
    std::string& line = lines_[place.line];
    line = line.substr(0, line.find('=') + 1) + " " + text;
    return;
  }
  const std::string entry = std::string(key.substr(dot + 1)) + " = " + text;
  if (place.section >= 0) {
    lines_.insert(lines_.begin() + place.section + 1, entry);
    return;
  }
  if (!lines_.empty() && !lines_.back().empty()) {
    lines_.emplace_back();
  }
  lines_.push_back("[" + std::string(key.substr(0, dot)) + "]");
  lines_.push_back(entry);
}

bool SettingsFile::Save() const {
  std::filesystem::path next = path_;
  next += L".new";
  {
    std::ofstream file(next, std::ios::trunc);
    for (const std::string& line : lines_) {
      file << line << '\n';
    }
    file.flush();
    if (!file) {
      return false;
    }
  }
  return MoveFileExW(next.c_str(), path_.c_str(), MOVEFILE_REPLACE_EXISTING) != 0;
}
