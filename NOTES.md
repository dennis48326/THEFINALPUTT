# The Final Putt: notes

How the port works, what was found out, the tests and the open points. How to play and build it: [`README.md`](README.md). The plan and its stages: [`PLAN.md`](PLAN.md).

**Status (2026-12-30):** everything in the plan up to stage 5, the launcher and online play work. Next is stage 6, playing it through.

"NHL 11" and "the Hobbit" are two earlier ReXGlue ports by the same author, not published; the SDK patch began there.

The launcher's Settings page writes `tw14.toml` beside the program and leaves its other lines alone. `--launcher` first opens the
launcher and hands the other arguments to the game. A misspelled setting is only a warning in the log.

## Online

The launcher's **Online** page signs in with Discord, once on each PC. From then on the game signs in by itself, to the user's own server
(`majesticjupiter.com`, UDP port 32360), which stands in for Xbox Live and for EA's servers. It is the same program that serves ESPN NFL 2K5
and NHL 2K5: `server/` in [FOURTHDOWN](https://github.com/dennis48326/FOURTHDOWN), with its README. The player's key is `tw14_online.key` next to the program: whoever has it is that player. Never copy it to another PC with the game: both are then the same player, the server throws out the one who was there first, and a Discord sign-in on either changes both.

- `tw14.toml`, under `[tw14]`: `server_override = "<address[:port]>"` for another server; `discord_name` is written by the launcher (empty: offline).
- Pieces: `src/online.cpp` (sign-in before the game starts), `live/live360.c` (connection, friends, the way for EA's servers; developed in the FOURTHDOWN tree, CMake finds
  it by `LIVE_HOME`, the copy here otherwise), `rex/xam/live.h` in the SDK copy (what the console answers), a hook on `sub_82A24930` (EA without TLS), and on the server
  `blaze.cpp` with `games/tw14/game.txt` and `ea.txt`.
- `TW14_GAME_LOG=<file>` writes EA's own messages; the server's `--verbose` log has each question to EA.
- Works: LOBBY (rooms, chat, quick messages), Quick Match (search, Create Session, the list of sessions), matches for two to four, invitations,
  voice chat, ONLINE STATISTICS and ONLINE LEADERBOARDS. The packets of a match go through the server, so no port has to be opened at the players' homes.
- Invitations: the game only has them for "Play A Friend" (A again on its page: "Invite to Game"). The list shows friends who are in the game now. The one
  invited is asked on the screen: "Not now" or "Join".
- Only ranked matches count for statistics and leaderboards; "Play A Friend" is not ranked. Leaving a ranked match early (or a crash) is a loss and a round not finished; if one player is
  left then, he has won. Which statistics and boards there are is in `ea.txt`.
- On the leaderboard page LT and RT have to be held for a moment to go to another board.
- Voice: `src/voice.cpp`, setting `tw14.voice` = `off`, `listen` (default) or `talk`, "Voice chat" in the launcher. The microphone is opened only with `talk`.
  The game records at 16000 a second and plays at 8000; its own conversion is 0.8 % flat, as on the console.
- Not there yet: country clubs, connected tournaments, news. Those are questions the server still answers with "not known".
- `tools\live_stacks.py <pid> [frames]` shows where each thread of a running (hung) copy is. `TW14_COPY=2` lets `tools\game.ps1` run a second copy.

## Build

1. `build_sdk.ps1`: the SDK (`sdk\rexglue-sdk`), v0.15.0 with `toolkit/rexglue-sdk.patch`. Builds RelWithDebInfo and Release
   (`rexglue.exe` only installs with Release). It removes its own entry from CMake's package registry, so other
   ports keep finding their own SDK.
2. In `tw14`: `..\sdk\rexglue-sdk\out\install\win-amd64\bin\rexglue.exe codegen tw14_manifest.toml`
3. `tw14\build.ps1`

Send the output of the scripts to a file from outside (`powershell -File build.ps1 > log 2>&1` in Git Bash). `*>` inside
PowerShell turns a CMake warning into a failure.

## What the port adds so far

- `src/main.cpp`: finds the disc image; host folders at `\Device\cache0` and `cache1` (from NHL 11; the game does link
  `cache:` to both); no error dialogs.
- `src/main.cpp`, two graphics settings, both for the golfer's face. The game draws the face texture once on the GPU:
  - `gpu.xenos.async_shader_compilation` = false. With background compiling the SDK skips draws whose shaders aren't ready,
    so with an empty shader cache the face stayed black.
  - `gpu.xenos.readback_resolve` = once. On a course the CPU reads the texture back; without this the face is black and
    the neck red. `once` is new, added to this port's SDK copy (`src/gpu/xenos/command_processor.cpp`,
    `SkipReadbackOfRepeatedResolve`, called by both drivers): it reads back like `full`, but not the targets that are drawn
    again within 3 frames. `full` made the CPU wait for the GPU about 26 times a frame; at double resolution that gave 20
    to 27 fps. With `once` there are no waits on a course. A golfer's portrait is made this way too, when the golfer is saved.
    - Grass (2026-12-30): the CPU also reads the map of where grass grows (`sub_830FDC10`), after each step of the map to
      another cell. "once" left that out when steps followed each other within 3 pictures, so tall grass was missing in
      squares at the edge of the rough, or everywhere, until the player turned. The hook of `sub_83115D60` now names the map to
      the SDK (`rex/readback_hints.h`, new in this port's copy). Outdated maps before: 237 of 285, after: 0 of 30. No change in
      frame rate while turning, both drivers. The exact two wedges of the report were not reproduced, only missing grass.
- `src/tw14_hooks.cpp`:
  - `sub_82542558` (controller state) also reads a test controller from the file in `TW14_PAD_FILE`.
  - `sub_83364370` (one sound update) waits for the mixer thread when more than 64 KB of sound commands are queued. When a
    hole ends, the game (`sub_83364548`) repeats this update without a pause until all sounds have stopped. The queue is
    256 KB, is emptied every 10 ms and has no check for its end; a PC filled it in about 8 ms and wrote over the mixer's data.
    That crashed the game at every hole change (4 of 4). With the wait: 2 of 2 fine.
  - `sub_83189228` (frame rate: 30 waits for every second screen refresh, anything else for every one). The game asks for 30
    on a course; with `tw14.frame_rate` = 60 it gets 60 (the default since 2026-12-28). The ball follows the clock.
  - `sub_82BBD5C8` (step of every body animation) and `sub_832932E8` (the backswing's spring): both moved a fixed amount per
    picture, so at 60 they ran twice as fast. At 60 on a course they now go by the time that has passed. The menus run at 60 on the
    console too and are left alone.
  - `sub_8254B620`, `sub_8254B6B0` (opening and closing a save): counted, so that Escape can wait.
- `src/launcher.cpp`, `launcher_draw.inc`: the launcher (Direct2D, no other files needed), from NHL 11 with its own look. The game is
  a second process of the same program; the launcher hides, waits for it to end and comes back, also after a crash.
- `src/settings_file.cpp`: edits `tw14.toml` line by line.
- `src/tw14_hooks.cpp`, more:
  - Hooks must take the place of the game's memory from the running hook. It is at 0x100000000, but at 0x200000000 when
    Windows has something there (1 of 71 starts); the first version of the hook above crashed then. `tools\otherbase.py`
    forces that case.

No fixes to the generated code were needed. The two code generator warnings about `sub_82804148` jumping to 0x828043E4 are harmless: the
word there is 0, padding after the function, so that case cannot happen.

`runtime.title_memory_mb` is at the SDK's default. NHL 11 needed 0; not needed up to here.

## Tested (Direct3D 12, 1280x720, RTX 2080 SUPER)

- EA Sports intro with sound, title screen within 12 seconds, picture clean. 58.9 frames per second over the first 20 s.
- Start: "The connection failed" (no Xbox Live), OK, autosave notice. The game goes on offline.
- Closing the window ends the program.
- First start: notices, opening movie, tutorial prompt, main menu. A golfer made with the game's own on-screen keyboard;
  after a restart the settings and the golfer load.
- Holes from tee to cup: Augusta Par 3 hole 1; East Lake hole 1 (several times) and hole 2, on to the third tee in one run.
  Sound still plays after the hole changes.
- Before stage 5: 30 frames per second on a course (the game's own limit), 60 in menus. A hole load gives one gap of 0.3 to 0.5 s.

### Stage 4, graphics

- Cube maps are sampled with `sample_b` instead of `sample_d` on NVIDIA cards (`dxbc_translator_fetch.cpp`, `dxbc.h`; 2027-01-01, from
  NHL 11, whose README has the cause). The driver's own measuring shader versions get `sample_d` wrong in one pixel of four there. Two shaders
  here had it; no specks were seen on two courses at 1440p, before or after, also with the driver made to measure.
- Direct3D 12 and Vulkan at the same light give the same pictures: Pebble Beach, Sawgrass, East Lake at night, Kiawah,
  Birkdale in steady rain, and the start of a quick tournament at Sheshan with spectators. St Andrews, Mission Hills and Augusta
  seen on both, in different light. No picture faults found. The other 16 courses were not opened in this stage.
- Double resolution, the last six of those on both drivers: 30 fps, no specks (`specks.py`, 0 of 82 pictures), about 2 GB of render targets.
- The first Vulkan course with an empty shader cache froze for 5.3 and 3.8 s while shaders were made; not again after.
- Only the first one or two shots of a hole were looked at, not whole rounds.

### Stage 5, speed

Frames per second at 60, per 20 s of play, without the second in which a course loads:

| Course | Draws per frame | D3D12 | D3D12, double | Vulkan | Vulkan, double |
|---|---|---|---|---|---|
| Sawgrass hole 2 (heaviest) | 4270 | 60 | 58 to 60 | 60 | **40 to 44** |
| Mission Hills hole 2 | 3930 | - | 59 to 60 | 60 | - |
| Kiawah hole 1 | 3590 | - | 60 | 60 | - |
| Birkdale hole 1, steady rain | 3480 | - | 60 | - | - |
| Sheshan tournament, crowds | 3380 | 59 to 60 | 59 to 60 | 59 to 60 | - |
| East Lake hole 1, night | 3080 | - | 59 to 60 | - | - |
| St Andrews hole 1 | 2290 | - | 59 to 60 | - | - |

- Almost all frames take 16.7 ms (99% under 18 ms, or 33 ms where a few were late). A course load has one gap of 0.13 to 0.43 s.
- Those numbers are from before `gpu.xenos.early_uploads`, see below.
- Same ball at 30 and 60 (animations too, since the fix below), checked with `shots.py`, which switches the rate between swings in one session (the wind differs between
  sessions and changes the distance by 2 to 5): full, half, crooked and slow swings and putts have the same distance, height,
  direction, flight time and time until the golfer stands at the ball again, within the spread of repeated swings. One difference: the
  ball leaves about 0.05 s sooner after the stick is pushed (0.1 to 0.2 before the animation fix).
- First run with an empty shader cache (Direct3D 12, 131 shaders made): longest gap 0.43 s. NVIDIA's own cache was not
  emptied, so a new PC may be slower.
- Not checked at 60: whole rounds, career events, cut scenes other than those around a shot, and timed challenges.

### Speed, second round (what NHL 11 and the Hobbit gained from, tried here)

Sawgrass hole 2, 1440p, 60 fps, RTX 2080 SUPER, `perf.ps1` (same presses each time, one run each):

| Setting | fps | GPU ms per frame | Render passes |
|---|---|---|---|
| Direct3D 12, before | 59 to 60 | 15.4 to 16.5 | - |
| Direct3D 12, `early_uploads` (now the default) | 59 to 60 | 12.4 to 14.5 | - |
| Vulkan, before | 40 to 46 | 21.7 to 24.8 | 670 to 760 |
| **Vulkan, `early_uploads` (now the default)** | **59 to 60** | 14.2 to 16.2 | 85 to 105 |
| Vulkan `fsi` | 17 to 30 | 30 to 35 | 610 to 690 |
| `exact_write_invalidation`, both drivers | no change | no change | |
| Direct3D 12 `rov` (the Hobbit's gain) | graphics device lost while the course loads | | |

- `gpu.xenos.early_uploads` is new in this port's SDK copy (`shared_memory.cpp`, both drivers' `shared_memory.cpp` and
  `command_processor.cpp`). The SDK copied new vertex data to the GPU between draws, which ends a render pass each time. Data that
  nothing in the submission has used yet now goes in front of the submission. Pictures compared on Sawgrass and Sheshan: no difference seen.
- Sheshan tournament with crowds, 1440p, 60: Direct3D 12 59 to 60 fps; Vulkan 55 (18 ms GPU, not looked into further).
- 60 against 30 after the animation fix: the club is at the same place at the same time (`clubpose.py`); the ball leaves 1.19 to 1.21 s after
  the backswing starts against 1.23 to 1.27 (was 1.04), same distance and height. Filmed side by side (`film.py`, `scenes.ps1`): full
  swing, follow-through, putt, tournament opening and the other golfers' shots last the same. Not checked: whole rounds, career, challenges.

Open:

- The title screen is close to silent (level under 0.001, intro 0.466). Not known whether the console plays music there.
- In one run the program's memory was 1475 MB after a few minutes on the title screen, against 640 MB in the others.
  Cause not looked into.
- A short press of Start (0.12 s) in that same run did nothing visible; 0.3 s worked in the next one.
- 8 "invalid texture fetch constant" warnings while the title screen loads. Nothing wrong seen in the picture.
- A real controller and the keyboard not tried on a course. Triple resolution not tried.
- Memory on a course: 1.27 GB on hole 1, 1.38 GB at the third tee. Not followed over a full round; do that in a long test.
- A golfer saved before the readback setting has no portrait; change its appearance and save, then it has one (checked).
- Coins and status points are only given when signed in to EA's servers, which are closed.

### Online (local server, stand-in for Discord)

- Signed out in the middle (same account elsewhere, or server gone): connections to EA's servers are refused then (`l3_port` 0, WSAECONNREFUSED in the SDK's `xam_net.cpp`). Before, they were accepted and closed: the game queued a "resume session" for each of about 1000 tries and ran out of stack when it cancelled them (crash on going back from Quick Match, seen on two PCs 2026-12-30, 3 of 3 here with the sign-out 2 to 3 s after the main menu; 0 of 3 since). Server back after an outage: SIGN IN works again. The log and the launcher say when the account signed in on another PC.
- Launcher: Online page, sign-in through a browser stand-in, sign-out; Play afterwards starts the game online under the Discord name.
- Game: signs in to the server and to "EA" (redirector, Blaze login, settings), stays signed in at the menus, gets the two test friends;
  a friend in NFL 2K5 sees the player come and go.
- Two copies on one PC with a local server (2026-12-29): lobby and chat both ways; Create Session, found in the list, joined; both searching are put in one
  match; both play at once, hole 1 to its end and on to hole 2; the opponent quits: "Connection lost", back to the menu; search cancelled or without an
  opponent.
- The course's name in the lobby and on the loading screen, and the score by the name on the later holes: wrong at first, right since 2026-12-30.
- A ranked nine-hole match to its end: both results counted, 49 strokes each. An opponent who leaves, or whose game is killed: "The connection to your opponent has been
  lost", back to the menu, a search starts from there; the loss is his. Three and four players: lobby, loading screen, first hole; one of four leaves: the others play on.
- Invitation sent, declined, and accepted, by controller. Voice with test tones both ways, not with a real microphone.
- In a test on 2026-12-29 both copies crashed in the graphics driver at the same moment and Windows restarted (0xEF). Cause not known.
- Empty boxes after Start, only when signed in (2027-01-01): the server had learnt to answer questions for texts (for NHL 11) and had none for this game, so the pages that ask for an EA account were empty. `[new player] FirstTimeFlag = 0` in the server's `ea.txt` skips them; `[texts]` has the words for country clubs. After a change to the server, start this game signed in.
- Country clubs: join and create open; creating one was not tried to the end.
- Server gone for 40 s: "Connection lost", the game goes on, Sign in to EA works once it is back. Server down at the start: 4 s, then offline. Without
  an account: as before.
- Not tried: matches on the real server, three or four players to the last hole, a real microphone, two PCs in different homes, whether coins and status points are given while online.

### Launcher (simulated keys and mouse)

- All pages; every setting changed by keyboard and back by mouse, right in `tw14.toml`; the game started with 1440p, Vulkan and a window.
- Start, and Escape back from the title screen and from the practice tee; saves unchanged. Game killed: the launcher says so. A second
  launcher closes itself. Game window closed: both end. No disc image: the launcher says so. Start with arguments: no launcher.
- 30 fps on the practice tee, 60 in menus. With keys only: club changed, ball addressed, a 175 m shot with S and W.
- Not tested: a real controller in the launcher, and Escape while a save is being written.

### RecompLauncher (2027-01-01)

- `src/data_folder.cpp` (from NHL 11): `--data` and `RECOMPLAUNCHER_DATA`. Without them everything is where it was.
- The release zip, unpacked in a folder with a space and an accent and started with RecompLauncher's arguments and variables: the game opens
  at once, from the disc image and from a folder with the disc's files; settings written the way RecompLauncher does were used (window,
  Vulkan, 1440p, 30 fps); Escape ends it with code 10 and nothing opens after it; another game's disc and a missing one give 20. `--launcher`
  opens the launcher, and the game comes back to it. Settings, first save, cache, logs and key were all in the data folder.
- The key is in `online`, which is left out of `saves` in `recomplauncher.json`: RecompLauncher's cloud saves would take it to other PCs, and two PCs with
  one key throw each other out.
- The disc's size and CRC32 are Redump's (disc 113291). The file passes RecompLauncher's schema, checked with a small script of our own.
- Not tried: RecompLauncher itself, a PC without Visual Studio, Linux (Proton).

## Test tools (`tools`)

For speed: `perf.ps1 <run> "<settings>"` measures Sawgrass hole 2, `gputime.py <csv>` prints fps and GPU times. For 30 against 60:
`film.py` (a shot at both rates on one sheet), `clubpose.py`, `scenes.ps1` / `still.py` (a tournament filmed without presses).
For finding code: `tw14_cover\` (not in the repository) is a second, instrumented build of the game (about 1 GB, can be deleted) that counts function calls;
start it with `TW14_EXE` set to its program; `cover.py`, `cover_diff.py`, `floats.py`, `stacks.py` read it. `src\watch.cpp`: put
"<address> <hits>" in `tw14\logs\watch_at.txt` to log who writes an address. `strs.py <regex>` finds text and its users.

From NHL 11: `game.ps1 start|do|stop` (steps such as `start:0.3`, `a:0.3`, `wait:5`, `shot:name`), `audio_level.ps1 <pid>`,
`frames.py`, `sheet.py`, `crash.sh`, `show.sh`, `check_labels.py`, `soak.ps1`, `specks.py`. New: `peek.py <pid> <address> [words]`
reads the running game's memory. `crash.sh` and `soak.ps1` have not been used here yet; `specks.py` was run from `HOCKEY\tools`.
`go.ps1 <steps>` runs steps in the running game; each `s` takes a picture, joined into `tw14\logs\<run>\sheet.png` (after a crash
an old picture can show up in it). `round.ps1 <run> <times down> [settings]` starts the game and stops at "Play Now" of a
practice round; it stops when the game does not know a setting. `tour.ps1` photographs a list of courses with chosen holes, weather and time
(list places and values in its head), `tournament.ps1` the start of a quick tournament, `compare.py` puts two runs side by side.
`torange.ps1` / `togreen.ps1 <run> [settings]` stop on the practice tee / putting green, `totee.ps1` at a first tee.
`shots.py <pid> <csv> <swings> <times> [30,60]` plays timed swings there and measures the ball (its place is at 0x8370A178);
for putts its table uses a stale start point, work from the CSV. `ballfind.py` found that address.
`callers.sh <address>` lists the functions that call one.
A swing: `a:0.3 wait:3 stick:0/-1/0/0:0.9 stick:0/1/0/0:0.4` (full). Shorter back = shorter shot: about 0.6 for a 6 m putt,
0.45 for a tap-in. Push fully forward, or the stroke is cancelled.
`keys.py <pid> 53:0.8 57:0.3` sends keyboard messages to the game (here S, then W: a swing).
