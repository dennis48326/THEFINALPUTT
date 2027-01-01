#!/bin/bash
# callers.sh <ADDR>...: functions that call a recompiled function (run in the tw14 folder)
for a in "$@"; do echo "== callers of $a"; awk -v t="sub_$a(ctx, base)" '/^DEFINE_REX_FUNC/{f=$0} index($0,t)&&f!~t{print f}' generated/default/*recomp*.cpp | sort | uniq -c; done
