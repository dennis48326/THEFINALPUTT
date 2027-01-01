#!/bin/sh
# Names the game functions on the crash stack of a log: crash.sh <log>   (run in the tw14 folder)
LP=$(ls -d "/c/Program Files/Microsoft Visual Studio"/*/*/VC/Tools/Llvm/x64/bin/llvm-symbolizer.exe | tail -1)
grep -oE "tw14.exe\+0x[0-9a-f]+" "$1" | sed 's/.*+//' | head -${2:-24} | while read o; do printf "%s %s\n" $o "$("$LP" --obj=out/build/win-amd64/RelWithDebInfo/tw14.exe --relative-address $o --functions=linkage --no-inlines | head -2 | tr '\n' ' ')"; done
