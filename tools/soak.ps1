# Plays a running match by itself: soak.ps1 <minutes> [first picture number].
# Pictures soak<n> every 40 seconds. Backs out of menus with B, and stops in one it cannot leave.
param([double]$Minutes=4,[int]$First=0)
Add-Type -AssemblyName System.Drawing
$g="$PSScriptRoot\..\tools\game.ps1"; $r=New-Object Random (7+$First); $end=(Get-Date).AddMinutes($Minutes); $n=$First; $next=Get-Date; $stuck=0
$out=[IO.File]::ReadAllText("$PSScriptRoot\..\tw14\logs\running.txt").Split('|')[1]
function Test-Menu { # the silver bar over the black EA SPORTS bar
  $b=New-Object Drawing.Bitmap "$out\probe.png"; $hit=0
  foreach ($x in 330,420,500,580) { $s=$b.GetPixel($x,443); $k=$b.GetPixel($x,461); if ($s.B -gt 130 -and $s.B -ge $s.R -and $k.R -lt 40 -and $k.G -lt 40 -and $k.B -lt 40) { $hit++ } }
  $b.Dispose(); $hit -ge 3
}
while ((Get-Date) -lt $end) {
  $s=@(); foreach ($i in 1..4) { $x=[Math]::Round($r.NextDouble()*2-1,2); $y=[Math]::Round($r.NextDouble()*1.4-0.4,2); $s+="stick:$x/$y/0/0:1.2"; $s+=@('rt','a','stick:0/1/0/-1:0.4','lb','a','x')[$r.Next(6)]; if ($r.Next(3) -eq 0) { $s+='stick:0/1/0/1:0.25' } }
  if ((Get-Date) -ge $next) { $s+="shot:soak$n"; $n++; $next=(Get-Date).AddSeconds(40) }
  $s+='shot:probe'
  & $g do @s | Where-Object { $_ -match 'exited|not running' } | ForEach-Object { $_; $script:dead=$true }
  if ($dead) { exit 1 }
  if (Test-Menu) { $stuck++; if ($stuck -gt 4) { "stopped in a menu after picture $($n-1)"; & $g do shot:stuck | Out-Null; exit 0 }; & $g do b wait:1.5 b wait:1.5 b wait:2 | Out-Null } else { $stuck=0 }
}
"pictures up to $($n-1)"
