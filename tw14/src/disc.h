#pragma once

#include <filesystem>

// The disc image: the first Tiger Woods .iso in the program's folder or one above it.
std::filesystem::path FindDisc();
