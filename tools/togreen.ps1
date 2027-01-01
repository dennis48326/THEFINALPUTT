# Starts the game and stops on the putting green, golfer standing. usage: togreen.ps1 <run name> [settings]
param([string]$run, [Parameter(ValueFromRemainingArguments)]$rest)
$g = "$PSScriptRoot\game.ps1"
& $g start $run "--perf.counters_csv=$PSScriptRoot\..\tw14\logs\$run.csv" @($rest | Where-Object { $_ })
& $g do wait:12 start:0.3 wait:3 a:0.3 wait:3 a:0.3 wait:5 a:0.3 wait:5 start:0.3 wait:8 a:0.3 wait:2 down:0.2 wait:0.6 down:0.2 wait:0.6 down:0.2 wait:1 a:0.3 wait:6 a:0.3 wait:6 a:0.3 wait:30 down:0.12 wait:1 a:0.3 wait:12 shot:range
