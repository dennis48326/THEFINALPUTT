#!/bin/bash
# Names the functions in tw14\logs\watch.txt, one line per different stack: hits.sh [lines]
cd "$(dirname "$0")/../tw14/logs"; LP=$(ls -d "/c/Program Files/Microsoft Visual Studio"/*/*/VC/Tools/Llvm/x64/bin/llvm-symbolizer.exe | tail -1)
sed 's/.*value \([0-9a-f]*\) stack//' watch.txt | grep rip | sort | uniq -c | sort -rn | head -${1:-6} | while read n l; do echo "$n: $(for o in $(echo $l | grep -oE '0x[0-9a-f]+'); do "$LP" --obj=../out/build/win-amd64/RelWithDebInfo/tw14.exe --relative-address $o --functions=linkage --no-inlines | head -1 | sed 's/__imp__//'; done | uniq | tr '\n' ' ')"; done
