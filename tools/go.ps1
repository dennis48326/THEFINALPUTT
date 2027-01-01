# Runs steps of game.ps1 and joins the pictures s1, s2, ... taken by "s" steps into logs\<run>\sheet.png.
# usage: go.ps1 a:0.3 wait:3 s down:0.2 s ...
$g = "$PSScriptRoot\game.ps1"; $out = [IO.File]::ReadAllText("$PSScriptRoot\..\tw14\logs\running.txt").Split('|')[1]; $n = 0; $names = @()
$steps = foreach ($a in $args) { if ($a -eq 's') { $n++; $names += "s$n"; "shot:s$n" } else { "$a" } }
& $g do @steps
if ($names) { python "$PSScriptRoot\sheet.py" $out sheet @names }
