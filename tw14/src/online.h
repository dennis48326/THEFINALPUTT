#pragma once

#include <string>

namespace online {

// The server that stands in for Xbox Live and EA's servers. tw14.toml can name another one:
// server_override = "address[:port]" under [tw14].
inline constexpr char kServer[] = "majesticjupiter.com";

// Called once before the game starts. Signs in, for a player who has an account on `server`. Without an answer
// within 4 seconds the game plays offline until its next start.
void Start(const std::string& server, bool has_account);

// Signs out.
void Stop();

// Whether the player signed in at the start.
bool IsUsed();

// Whether the player was signed out because the same account signed in on another PC.
bool IsElsewhere();

}  // namespace online
