#pragma once

#include <string>
#include <vector>

namespace launcher {

// Exit codes of the game process that bring the launcher back. 0 (the window was closed) does not.
inline constexpr int kBackToLauncher = 10;
inline constexpr int kGameStopped = 11;
inline constexpr int kElsewhere = 12;  // as 10, and the account signed in on another PC meanwhile
// Only when RecompLauncher started the game: its copy of the game is missing or another release.
inline constexpr int kNoGame = 20;

// Shows the launcher and runs the game from it, in a second process, until the player quits.
// `arguments` go to the game.
int Run(const std::vector<std::wstring>& arguments);

// In the game: whether a launcher waits for this process to end.
bool IsWaiting();

// In the game: tells that launcher to come forward now, while the game shuts down behind it.
void CallForward();

// Starts a launcher, for a game that was started without one.
void Start(const std::vector<std::wstring>& arguments);

}  // namespace launcher
