# Films a quick tournament's opening, one shot and the scenes after it, without pressing anything in between, to compare speeds.
# usage: scenes.ps1 <run> [settings...]   pictures scenes_<run>_open.png, _after.png in tw14\logs, 24 each, 2 s apart
param([string]$run, [Parameter(ValueFromRemainingArguments)]$rest)
$g = "$PSScriptRoot\game.ps1"; $logs = "$PSScriptRoot\..\tw14\logs"
& $g start $run "--perf.counters_csv=$PSScriptRoot\..\tw14\logs\$run.csv" --perf.gpu_timing=true @($rest | Where-Object { $_ })
& $g do wait:12 start:0.3 wait:3 a:0.3 wait:3 a:0.3 wait:5 a:0.3 wait:5 start:0.3 wait:8 a:0.3 wait:3 down:0.12 wait:1 a:0.3 wait:5 a:0.3 wait:5 a:0.3 wait:6 start:0.3
$game = (Get-Process tw14 | Sort-Object StartTime | Select-Object -Last 1).Id
python "$PSScriptRoot\still.py" $game "$logs\scenes_${run}_open.png" 24 2
$tips = @(1..11 | ForEach-Object { 'a:0.3'; 'wait:3' })
& $g do @tips stick:0/-1/0/0:0.9 stick:0/1/0/0:0.4
python "$PSScriptRoot\still.py" $game "$logs\scenes_${run}_after.png" 24 2
& $g stop
