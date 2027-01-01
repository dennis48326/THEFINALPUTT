#!/bin/bash
# show the instructions of a recompiled function: show.sh <ADDR> (run in the project folder)
awk "/DEFINE_REX_FUNC\(sub_$1\)/{p=1} p{print} p&&/^}/{exit}" generated/default/*recomp*.cpp
