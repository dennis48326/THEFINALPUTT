# Photographs courses: starts the game, goes to the first tee, hits one shot, takes pictures, for each course in turn.
# usage: tour.ps1 <prefix> "<settings, without the -->" <course>:<places above Valhalla>[:<holes>[:<weather>[:<time>]]] ...
#   e.g. tour.ps1 dx "gpu.driver=d3d12" pebble:14 birkdale:11
# holes: 0 all, 1 first nine, 2 second nine, 3 three holes, 4 par 5s, 5 par 4s, 6 par 3s
# weather: 0 clear, 1 cloudy, 2 light rain, 3 steady rain; time: 0 morning, 2 afternoon, 3 late afternoon, 4 night
# Pictures (window size) go to tw14\logs\<prefix>_<course>: setup, tee, swing, fly1, fly2, next, next2
param([string]$prefix, [string]$settings, [Parameter(ValueFromRemainingArguments)][string[]]$courses)
$g = "$PSScriptRoot\game.ps1"
foreach ($c in $courses) {
  $n, $d, $holes, $weather, $time = $c.Split(':'); $run = "${prefix}_$n"
  & "$PSScriptRoot\round.ps1" $run "end-$d" @($settings.Split(' ') | Where-Object { $_ } | ForEach-Object { "--$_" })
  function Right([int]$k) { if ($k) { 1..$k | ForEach-Object { 'right:0.12'; 'wait:0.6' } } }
  if ($holes) { $set = @('up:0.12','wait:1','a:0.3','wait:3','back:0.3','wait:1.5','full:reset') + @(Right $time) + @('down:0.12','wait:0.6') + @(Right $weather) +
    @(1..4 | ForEach-Object { 'down:0.12'; 'wait:0.6' }) + @(Right $holes) + @('full:set','start:0.3','wait:3','down:0.12','wait:1','full:setup')
    & $g do @set }
  $tips = @(1..7 | ForEach-Object { 'a:0.3'; 'wait:3' })
  & $g do a:0.3 wait:3 a:0.3 wait:28 full:load a:0.3 wait:4 full:tee @tips full:swing stick:0/-1/0/0:0.9 stick:0/1/0/0:0.4 wait:1.5 full:fly1 wait:3 full:fly2 wait:14 full:next a:0.3 wait:4 full:next2
  & $g stop
}
