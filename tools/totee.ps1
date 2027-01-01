# Starts the game and stops at the first tee, ready to swing. usage: totee.ps1 <run name> <places above Valhalla> <holes> [settings]
param([string]$run, [string]$d, [int]$holes, [Parameter(ValueFromRemainingArguments)]$rest)
$g = "$PSScriptRoot\game.ps1"
& "$PSScriptRoot\round.ps1" $run "end-$d" @($rest | Where-Object { $_ })
$r = @('up:0.12','wait:1','a:0.3','wait:3','back:0.3','wait:1.5','down:0.12','wait:0.6')
1..4 | ForEach-Object { $r += 'down:0.12','wait:0.6' }
if ($holes) { 1..$holes | ForEach-Object { $r += 'right:0.12','wait:0.6' } }
$r += 'start:0.3','wait:3','down:0.12','wait:1','a:0.3','wait:3','a:0.3','wait:28','a:0.3','wait:4'
1..7 | ForEach-Object { $r += 'a:0.3','wait:3' }
& $g do @r shot:tee
