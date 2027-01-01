# The Final Putt

Tiger Woods PGA TOUR 14 (Xbox 360) as a native Windows program. The game's own code is statically recompiled to C++ with the
[ReXGlue SDK](https://github.com/rexglue/rexglue-sdk) and built for x64. Graphics: Direct3D 12 or Vulkan. Controllers, keyboard and sound: SDL3.
The game's data is read straight from your disc image; none of it is in the program or in this repository.

<a href="https://recomplauncher.com"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

- Courses at 60 frames per second (the console: 30, which is still a choice), 1280x720 or 2560x1440.
- Its own launcher for the picture, the sound and the sign-in.
- Online play again, on a server that stands in for Xbox Live and EA's servers: lobby, Quick Match, matches for two to four,
  invitations, voice chat, statistics and leaderboards.

## What you need

- Windows 10 or 11, 64-bit, and a graphics card with Direct3D 12 or Vulkan (made and tested on an RTX 2080 SUPER).
- Your own copy of the game: the disc image (`.iso`, 7.3 GB) of *Tiger Woods PGA TOUR 14: Masters Historic Edition* (USA, Europe),
  title 454109A9, version 0.0.0.6. The program is made from that version's code; others don't work.

The [releases](https://github.com/dennis48326/THEFINALPUTT/releases) have the program ready to run. No game data is in it, so it needs your disc image. You can also build it
yourself (below).

## How to play

1. Download `The-Final-Putt-v<version>-Windows-x64.zip` from the releases and unpack it in a folder of its own, not in Program Files.
2. Put the disc image in the program's folder or in any folder above it. Its name has to begin with `Tiger Woods` and end in `.iso`. Nothing is unpacked.
3. Start `tw14.exe`. The launcher opens; the ball starts the game.
4. Escape goes back to the launcher; a save in progress is finished first.

Saves are in `user`, logs in `logs`, settings in `tw14.toml`, all beside the program.

The keyboard and a controller both act as controller 1:

| Keys | Controller | Use |
|---|---|---|
| Space, Backspace | A, B | choose or address the ball, go back |
| S, then W | left stick down, then up | swing at the ball |
| Shift + arrows | D-pad | move the aiming point, use menus |
| Q, E | triggers | change club |
| W, S | left stick up, down | zoom to the target, check the lie |
| arrows | right stick | stance, or where the club strikes the ball |
| L | X | change the shot, hold to reset the aim |
| 1 | LB | putt preview |
| F | press the left stick | practice swing |
| P | Y | pro tip in a practice round |
| Enter, Tab | Start, Back | pause, other options |
| Escape | | back to the launcher |

With any argument the game starts at once, without the launcher, for example
`tw14.exe --gpu.driver=vulkan --gpu.resolution_scale_x=2 --gpu.resolution_scale_y=2 --tw14.frame_rate=30`.

### RecompLauncher and other launchers

[RecompLauncher](https://recomplauncher.com) reads `recomplauncher.json` beside the program: it asks for your disc, and Play starts the
game with no other window. Settings, saves, cache, logs and the online key are then in the game's `recompdata` folder. To sign in for
online play, set "When You Press Play" to The Final Putt's launcher once. The same options work anywhere:

| Option | What it does |
|---|---|
| `--data=<folder>` | Everything the program makes goes there: `tw14.toml`, `saves`, `cache`, `logs`, `online` (the key). `RECOMPLAUNCHER_DATA` does the same |
| `--game_data_root=<image or folder>` | The game to play: the disc image, or a folder with its files (`default.xex`) |
| `--launcher` | Opens the launcher first |

Started by RecompLauncher (`RECOMPLAUNCHER=1`), Escape ends the game and RecompLauncher comes back. Exit codes: 0 and 10 a normal end,
12 signed out because the account signed in on another PC, 20 no game or another one.

## Online

On the launcher's **Online** page, sign in with Discord once; it opens your browser. From then on the game signs in by itself. The
server (majesticjupiter.com, UDP port 32360) is the one of [FOURTHDOWN](https://github.com/dennis48326/FOURTHDOWN), the ESPN NFL 2K5 port:
one account and one list of friends for all of its games. Match traffic goes through the server, so no port has to be opened at home.

- Invitations are on the game's "Play A Friend" page: A again on that page, then "Invite to Game".
- Only ranked matches count for statistics and leaderboards. Leaving one early is a loss.
- Voice chat: off, listen only (the default), or talk. The microphone is opened only with talk.
- Not there yet: country clubs, connected tournaments, news.

`tw14_online.key` beside the program is your key: whoever has it is you. Give it to nobody, and leave it out when you copy the
program to another PC.

## Build it yourself

You need Visual Studio with the C++ desktop tools and its "C++ Clang tools for Windows" (made with Visual Studio 2026), Git, and about 15 GB of space.
The commands are for PowerShell.

1. Get this repository, and the SDK at the version the port's changes are for:

       git clone https://github.com/dennis48326/THEFINALPUTT.git
       cd THEFINALPUTT
       git clone --branch v0.15.0 --recurse-submodules https://github.com/rexglue/rexglue-sdk.git sdk/rexglue-sdk
       git -C sdk/rexglue-sdk apply ../../toolkit/rexglue-sdk.patch

2. Put your disc image in this folder, with the name that is in `tw14/tw14_manifest.toml`
   (`Tiger Woods PGA Tour 14 - Masters Historic Edition (USA, Europe).iso`), or change the name there.

3. Build the SDK, make the game's C++ code from your disc, and build the game:

       powershell -ExecutionPolicy Bypass -File build_sdk.ps1
       cd tw14
       ..\sdk\rexglue-sdk\out\install\win-amd64\bin\rexglue.exe codegen tw14_manifest.toml
       powershell -ExecutionPolicy Bypass -File build.ps1

4. Start `tw14\out\build\win-amd64\RelWithDebInfo\tw14.exe`. To take the game elsewhere, copy `tw14.exe` and all `.dll` files beside it.

To pack it: `powershell -ExecutionPolicy Bypass -File build.ps1 release`, then `py -3 package.py <version>` writes
`dist\The-Final-Putt-v<version>-Windows-x64.zip` with `recomplauncher.json` at the top. Only a fixed list of names goes in: no game files,
settings, saves, logs or keys. The program itself contains code made from the game.

The code made in step 3 (`tw14/generated`, 290 MB) comes from the game: keep it to yourself.

## What is here

| | |
|---|---|
| `tw14/src` | the port: launcher, hooks into the game, online, voice |
| `live` | the connection to the server, a copy from FOURTHDOWN |
| `tw14/recomplauncher.json`, `tw14/package.py` | the file for RecompLauncher, and the script that packs the program with it |
| `toolkit` | the changes to the ReXGlue SDK, as a patch, with the SDK's licence |
| `tools` | scripts for tests, measurements and finding code |
| [`NOTES.md`](NOTES.md) | how it works, what was found out, tests and open points |
| [`PLAN.md`](PLAN.md) | the plan from before the work |

## Licence

MIT (`LICENSE`), except `toolkit/rexglue-sdk.patch`: changes to the ReXGlue SDK, which is under `toolkit/LICENSE.rexglue-sdk` (BSD 3-clause) and has
parts from the Xenia project. Tiger Woods PGA TOUR 14 belongs to its owners; this project has no connection to EA Sports, Tiger Woods, the PGA TOUR or Microsoft.
