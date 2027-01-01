# Starts the game and goes to the first tee of a practice round with the saved golfer, tips closed.
# usage: round.ps1 <run name> <times down from the course the list opens on (up if negative), or
#        end-<n>: n above the last course, Valhalla> [settings]
param([string]$name, [string]$down = "2", [Parameter(ValueFromRemainingArguments)]$rest)
$g = "$PSScriptRoot\game.ps1"
$rest = @($rest | Where-Object { $_ })
$csv = "--perf.counters_csv=$PSScriptRoot\..\tw14\logs\$name.csv"
& $g start $name $csv @rest
Start-Sleep 5   # a misspelled setting is only a warning in the log, and the run then tests nothing
$log = Get-ChildItem "$PSScriptRoot\..\tw14\logs\$name" -Filter *.log | Sort-Object LastWriteTime | Select-Object -Last 1
$bad = if ($log) { Select-String -Path $log.FullName -Pattern 'unknown setting' }
if ($bad) { & $g stop; throw "$name`: $($bad[0].Line)" }
& $g do wait:12 start:0.3 wait:3 a:0.3 wait:3 a:0.3 wait:5 a:0.3 wait:5 start:0.3 wait:8
$d = @(); if ($down -match '^end-(\d+)$') { $d = 'down:7','wait:1.5'; $down = "-$($Matches[1])" }
if ([int]$down) { $k = if ([int]$down -gt 0) { 'down' } else { 'up' }; $d += 1..[Math]::Abs([int]$down) | ForEach-Object { "${k}:0.12"; 'wait:0.5' } }
& $g do a:0.3 wait:2 down:0.2 wait:0.6 down:0.2 wait:1 a:0.3 wait:5 @d wait:1 a:0.3 wait:4 a:0.3 wait:4 a:0.3 wait:5 shot:setup

