# Starts a quick tournament (spectators and a second golfer), takes pictures of the first shots, then stops.
# usage: tournament.ps1 <run name> [settings...]   pictures in tw14\logs\<run name>
param([string]$run, [Parameter(ValueFromRemainingArguments)]$rest)
$g = "$PSScriptRoot\game.ps1"
& $g start $run "--perf.counters_csv=$PSScriptRoot\..\tw14\logs\$run.csv" @($rest | Where-Object { $_ })
& $g do wait:12 start:0.3 wait:3 a:0.3 wait:3 a:0.3 wait:5 a:0.3 wait:5 start:0.3 wait:8 a:0.3 wait:3 down:0.12 wait:1 a:0.3 wait:5 a:0.3 wait:5 a:0.3 wait:6 full:menu start:0.3 wait:30 full:t1 a:0.3 wait:6 full:t2 a:0.3 wait:6 full:t3 a:0.3 wait:6 full:t4
$tips = @(1..7 | ForEach-Object { 'a:0.3'; 'wait:3' })
& $g do @tips full:swing stick:0/-1/0/0:0.9 stick:0/1/0/0:0.4 wait:1.5 full:fly1 wait:3 full:fly2 wait:6 full:n1 wait:8 full:n2 a:0.3 wait:6 full:n3 a:0.3 wait:8 full:n4 a:0.3 wait:8 full:n5
& $g stop
