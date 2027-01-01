#pragma once

#include <filesystem>

// Where everything the program writes goes: --data=<folder>, or RECOMPLAUNCHER_DATA, which
// RecompLauncher sets. Empty when neither is given: then it goes beside the program.
std::filesystem::path DataFolder();

// Takes that folder from now on, for this process and for the game it starts.
void SetDataFolder(const std::filesystem::path& folder);

// RecompLauncher started the program. It shows what went wrong (exit codes, recomplauncher.json)
// and is what the player goes back to.
bool IsFromRecompLauncher();
