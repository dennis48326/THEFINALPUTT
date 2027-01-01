# The Final Putt, Tiger Woods PGA TOUR 14 (Xbox 360) on Windows: port plan

Written 2026-12-28. Status: stages 1 to 5 done the same day, see `NOTES.md`. The text below is the plan as first written.

Method: static recompilation with the ReXGlue SDK 0.15.0, as in two earlier ports, NHL 11 and LEGO The
Hobbit. The game's PowerPC code becomes C++ and is built as a native x64 program. The SDK supplies the
console's system calls, graphics, sound and input.

## What is here

| | |
|---|---|
| Disc | `Tiger Woods PGA Tour 14 - Masters Historic Edition (USA, Europe).iso`, game partition at 0xFD90000 |
| Program | one file, `default.xex` (22.0 MB), no separate modules |
| Title | 454109A9, media 61075E7C, version 0.0.0.6, built 2013-02-13 |
| Data | about 6.6 GB: 26 course folders (3.9 GB), characters, `.ast` archives (816 MB), 57 `.vp6` movies (671 MB) |
| Kinect | camera, identity and speech code is linked in, with its data files (`nuisp*`, `Nui*`, `data\grammar`) |

## Trial analysis

Run in a scratch folder, reading `default.xex` straight from the ISO.

- **No analysis errors**, 27 seconds, 84,661 functions, 289 MB of C++. NHL 11 failed here the first time and needed
  2 functions and 2 jump tables entered by hand.
- `check_labels.py` (NHL 11's test for misread jump tables): 0 bad functions.
- One warning: `sub_82804148` jumps to 0x828043E4, which the analysis put outside it. As generated, that path returns
  early. It sits next to the Kinect code. To be fixed in `config/functions.toml` in stage 1.
- 415 imports are named in the generated code. About 100 of them are only stubs in the SDK (NHL 11: about 36). Most
  of the extra ones are Kinect, Xbox Live screens and echo cancelling for the microphone.

Not known until it runs: whether it boots, how it draws, how fast it is.

## What carries over

| From | What | Use here |
|---|---|---|
| Hobbit | SDK built from source with 10 patched files | Start from this SDK, not the stock download |
| Hobbit | HDR resolve fix (white glare), memexport readback fix (torn geometry), Vulkan shader cache fix, profile setting fix | Already in that SDK |
| Hobbit | Game reads the ISO directly | No 6.6 GB copy |
| Hobbit | 60 fps hook on the engine's frame mode | Method only; the addresses are different |
| NHL 11 | `\Device\cache0` / `cache1` as host folders | Likely needed: this game also calls `IoCreateDevice` |
| NHL 11 | `runtime.title_memory_mb = 0` | Try if memory runs out; both are EA games of the same period |
| NHL 11 | No error dialogs, crash reports to the log, Escape waits for an open save | Copy |
| NHL 11 | Test controller from a file, `game.ps1`, `soak.ps1`, `frames.py`, `crash.sh` | Copy, rename, set new addresses |
| NHL 11 | Launcher (Direct2D, settings file, second process) | Copy, new look |

Library functions already found, for the hooks:

| Function | Address |
|---|---|
| Controller state (`XamInputGetState`) | `sub_82542558` |
| Open a save (`XamContentCreateEx`) | `sub_8254B620` |
| Free memory query (`MmQueryStatistics`) | `sub_82542368` |
| Cache driver (`IoCreateDevice`) | `sub_82552D88` |

## Stages

Each ends with something you can check.

1. **Project and first build.** Create `tw14\` (manifest, CMake, `build.ps1`, sources from NHL 11). Copy the patched
   SDK source into `TW14\sdk`, so that changes for this game can't break the Hobbit, and build it with debug symbols.
   Fix `sub_82804148`. *Check: `tw14.exe` links.*
2. **Boot to the title screen.** Expected work: cache folders, memory limit, stubs that return the wrong answer.
   *Check: a picture of the title screen, intro movie with sound.*
3. **Menus and a first hole.** Create a golfer, save, load after a restart, play one hole with the test controller.
   *Check: a hole from tee to cup, pictures at each step.*
4. **Graphics.** Grass, trees, water, shadows, crowds, and the character faces, on Direct3D 12 and Vulkan. Then double
   resolution. *Check: pictures of several courses by both drivers.*
5. **Speed.** Measure frame times on the heaviest courses. If the engine holds itself to 30, try 60 as in the Hobbit,
   and check that swing timing and ball flight stay the same. *Check: frame rate table.*
   Result: 60 is reached. Animations first played too fast; fixed the same day. Default 60 (user, 2026-12-28), 30 is a choice in the launcher.
6. **Playing it through.** Full 18-hole round, career, the Legends of the Majors mode, every course loaded once, long
   unattended runs. *Check: list of what was tested and what was not.*
7. **Launcher and controls.** Settings page, keyboard layout for the swing (the stick movement has to work on keys or
   the mouse), Escape back to the launcher. *Check: start to finish from the launcher.*
   Done 2026-12-28, before stage 6, at the user's request.

## Risks

| Risk | What is known | Plan |
|---|---|---|
| Kinect | The SDK reports "not connected", and the game also supports a controller | Leave it off. Kinect play and voice commands are left out |
| Decompression calls | `LDIDecompress` and its two partners are stubs in the SDK, and three separate parts of the program call them. Which ones the game uses is not known | If hit: implement them with the LZX code the SDK already has for `.xex` files |
| Rendering | Golf courses lean on foliage and long views, which neither earlier game had | Stage 4 is the least predictable one |
| Specks at double resolution | Seen in NHL 11 with Direct3D 12, cause not found; Vulkan was clean | Compare both, default to the clean one |
| EA servers | Online tournaments, country clubs and the store need them | Sign-in done with our own server (README, "Online"). Lobby, matches, results, statistics, leaderboards, invitations and voice too. Clubs and tournaments left out so far |
| Extra courses | Those sold as downloads are not on this disc | Only the disc's 26 course folders |

## How long

From the time stamps of the earlier projects: the Hobbit went from an empty folder to its title screen in about
15 minutes, NHL 11 in under an hour. Fixing and testing then took about 4 hours for the Hobbit and 12 for NHL 11.
Stages 1 and 2 should be similar here. Stages 3 to 6 depend on what turns up, mostly in the graphics.
