// The Final Putt - the player's sign-in to the server that stands in for Xbox Live and EA's servers. The part for every game is
// live/live360.h in the FOURTHDOWN source tree. This one hands it to the SDK's console.

#include "online.h"

#include <atomic>

#include <rex/logging/log_category.h>
#include <rex/xam/live.h>

#include "live360.h"
#include "live_game.h"
#include "live_proto.h"

REXLOG_CATEGORY(tw14, "Tiger Woods 14 port")

extern "C" const LiveGame live_game = {0x454109A9, "Tiger Woods PGA TOUR 14", "TW14", "tw14_online.key", 1};

namespace {

class Live final : public rex::xam::ILive {
 public:
  // Who the player is stays the same until the game ends. When a console's sign-in changes, this game
  // takes it for another player and quits, in the middle of a round too. A server that goes away
  // is instead one of EA's that does not answer, which the game knows how to handle.
  bool IsSignedIn() override { return true; }
  u64 GetXUID() override { return xuid; }
  std::string GetName() override { return name; }
  std::vector<rex::xam::LiveFriend> GetFriends() override {
    L3Friend list[100];
    const int count = l3_friends(list, 100);
    std::vector<rex::xam::LiveFriend> friends;
    for (int i = 0; i < count; ++i) {
      const L3Friend& f = list[i];
      friends.push_back({f.xuid, f.name, (f.state & LV_IS_ONLINE) != 0, (f.state & LV_IS_PLAYING) != 0,
                         (f.state & LV_SENT_REQUEST) != 0, (f.state & LV_GOT_REQUEST) != 0,
                         (f.state & LV_GOT_INVITE) != 0, f.session});
    }
    return friends;
  }
  u16 GetServerPort(const std::string& host, u16 port) override { return l3_port(host.c_str(), port); }
  u16 GetPeerPort(u64 whose, u16 port) override { return l3_peer_port(whose, port); }
  bool FindPeer(u16 local, u64* whose, u16* port) override {
    uint64_t found;
    uint16_t at;
    if (!l3_peer_at(local, &found, &at)) {
      return false;
    }
    *whose = found;
    *port = at;
    return true;
  }
  void OnBound(u16 port, u16 local) override { l3_bound(port, local); }
  void Invite(u64 whom, u64 session) override { l3_invite(LV_I_SEND, whom, session); }
  void AnswerInvite(u64 whom, bool yes) override { l3_invite(yes ? LV_I_YES : LV_I_NO, whom, 0); }

  u64 xuid = 0;
  std::string name;
};

Live g_live;
std::atomic<bool> g_used{false};
std::atomic<bool> g_elsewhere{false};

void Changed(int friends_only) {
  if (!friends_only) {
    char why[256] = "";
    if (l3_on()) {
      REXLOG_CAT_INFO(rex::log::tw14, "Online: signed in");
    } else {
      g_elsewhere = l3_why(why, sizeof(why)) == LV_ELSEWHERE;
      REXLOG_CAT_INFO(rex::log::tw14, "Online: not signed in. {}", why);
    }
  }
  rex::xam::NotifyLiveChange(true);
}

}  // namespace

namespace online {

void Start(const std::string& server, bool has_account) {
  if (!has_account || !l3_start(server.c_str(), Changed)) {
    return;
  }
  if (!l3_wait(4000)) {
    REXLOG_CAT_WARN(rex::log::tw14, "Online: no sign-in, the game starts offline");
    l3_stop();
    return;
  }
  char name[16];
  l3_name(name, sizeof(name));
  g_live.name = name;
  g_live.xuid = l3_xuid();
  g_used = true;
  rex::xam::SetLive(&g_live);
}

void Stop() {
  if (g_used.exchange(false)) {
    rex::xam::SetLive(nullptr);
    l3_stop();
  }
}

bool IsUsed() { return g_used; }

bool IsElsewhere() { return g_elsewhere; }

}  // namespace online
