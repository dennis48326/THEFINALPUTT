# Drives a running copy of the port for tests, without taking the keyboard or the window focus.
#   game.ps1 start <name> [settings...]   start it; log and pictures go to tw14\logs\<name>
#   game.ps1 do <step> <step> ...         steps: a b x y start back up down left right lb rb ls rs lt rt
#                                         (a press), <button>:<seconds> (a hold), stick:<lx>/<ly>/<rx>/<ry>:<seconds>
#                                         (-1..1), wait:<seconds>, shot:<file name>, full:<file name> (window size)
#                                         key:<virtual key number> (sent to the window, such as key:27 for Escape),
#                                         press:<same> (a real key press, only if its window is the active one),
#                                         esc (Escape in the game, also when its window is not the active one),
#                                         focus (makes the window the active one),
#                                         click:<x>/<y> (launcher, in its 1280x720 units), game / launcher (which of
#                                         the two processes the next steps are for)
#   game.ps1 stop
param([Parameter(Mandatory)][string]$Action, [Parameter(ValueFromRemainingArguments)][string[]]$Rest)
$root = (Resolve-Path "$PSScriptRoot\..\tw14").Path; $copy = $env:TW14_COPY  # 2 = a second copy next to the first: own controller file and saves
$pad = "$root\logs\pad$copy.txt"; $state = "$root\logs\running$copy.txt"
Add-Type -AssemblyName System.Drawing
Add-Type -TypeDefinition @'
using System; using System.Runtime.InteropServices;
public static class W {
  [DllImport("user32.dll")] public static extern bool PrintWindow(IntPtr h, IntPtr dc, uint f);
  [DllImport("user32.dll")] public static extern bool GetWindowRect(IntPtr h, out R r);
  [DllImport("user32.dll")] public static extern bool SetProcessDPIAware();
  [DllImport("user32.dll")] public static extern bool PostMessageW(IntPtr h, uint m, IntPtr w, IntPtr l);
  [DllImport("user32.dll")] public static extern IntPtr GetForegroundWindow();
  [DllImport("user32.dll")] public static extern uint GetWindowThreadProcessId(IntPtr h, out uint id);
  [DllImport("user32.dll")] public static extern void keybd_event(byte k, byte s, uint f, UIntPtr e);
  [DllImport("user32.dll")] static extern bool SetForegroundWindow(IntPtr h);
  [DllImport("user32.dll")] static extern bool AttachThreadInput(uint a, uint b, bool on);
  [DllImport("kernel32.dll")] static extern uint GetCurrentThreadId();
  public static void Focus(IntPtr h) { uint o; uint t = GetWindowThreadProcessId(GetForegroundWindow(), out o), me = GetCurrentThreadId();
    AttachThreadInput(me, t, true); SetForegroundWindow(h); AttachThreadInput(me, t, false); }
  public struct R { public int l,t,r,b; }
}
'@
[W]::SetProcessDPIAware() | Out-Null
function Set-Pad([int]$b=0,$s=@(0,0,0,0),[int]$lt=0,[int]$rt=0) {
  $line = '{0:x} {1} {2} {3} {4} {5} {6}' -f $b,[int]($s[0]*32767),[int]($s[1]*32767),[int]($s[2]*32767),[int]($s[3]*32767),$lt,$rt
  for ($i=0;$i -lt 20;$i++) { try { [IO.File]::WriteAllText($pad,$line); return } catch { Start-Sleep -Milliseconds 3 } }
}
if ($Action -eq 'start') {
  $name = $Rest[0]; $out = "$root\logs\$name"; New-Item -ItemType Directory -Force $out | Out-Null
  Set-Pad; $env:TW14_PAD_FILE = $pad; $env:REX_TEST_PAD_FILE = $pad; $env:TW14_WATCH_FILE = "$root\logs\watch_at.txt"
  $a = @("--app.log_root=$out","--app.user_root=$root\userdata$copy",'--log.level=debug') + @($Rest | Select-Object -Skip 1 | Where-Object { $_ })
  $exe = if ($env:TW14_EXE) { $env:TW14_EXE } else { "$root\out\build\win-amd64\RelWithDebInfo\tw14.exe" }
  $p = Start-Process $exe -ArgumentList $a -WorkingDirectory $root -PassThru
  [IO.File]::WriteAllText($state,"$($p.Id)|$out"); "started $($p.Id)"; exit
}
$id,$out = [IO.File]::ReadAllText($state).Split('|'); $p = Get-Process -Id $id -ErrorAction SilentlyContinue
if (-not $p) { 'the game is not running'; exit 1 }
if ($Action -eq 'stop') { Set-Pad; $p.CloseMainWindow() | Out-Null; if ($p.WaitForExit(8000)) { 'closed' } else { $p.Kill(); 'killed' }; exit }
$buttons = @{up=1;down=2;left=4;right=8;start=0x10;back=0x20;ls=0x40;rs=0x80;lb=0x100;rb=0x200;a=0x1000;b=0x2000;x=0x4000;y=0x8000}
for ($n=0;$n -lt $Rest.Count;$n++) { $step=$Rest[$n]
  $f = $step.Split(':'); $k = $f[0].ToLower()
  if ($p.HasExited) { "the game exited before '$step'"; exit 1 }
  if ($k -eq 'wait') { Start-Sleep -Milliseconds ([int]([double]$f[1]*1000)); continue }
  if ($k -eq 'game') { $c = Get-CimInstance Win32_Process -Filter "ParentProcessId=$id and Name='tw14.exe'" | Select-Object -First 1
    if ($c) { $p = Get-Process -Id $c.ProcessId; "game $($p.Id)" } else { 'no game process' }; continue }
  if ($k -eq 'launcher') { $p = Get-Process -Id $id; continue }
  if ($k -eq 'esc') { for ($i=0;$i -lt 20;$i++) { try { [IO.File]::WriteAllText($pad,'0 0 0 0 0 0 0 1'); break } catch { Start-Sleep -Milliseconds 3 } }; Start-Sleep -Milliseconds 150; Set-Pad; continue }
  if ($k -eq 'focus') { $p.Refresh(); [W]::Focus($p.MainWindowHandle); Start-Sleep -Milliseconds 300; continue }
  if ($k -eq 'press') { $o = 0; [W]::GetWindowThreadProcessId([W]::GetForegroundWindow(),[ref]$o) | Out-Null
    if ($o -ne $p.Id) { "not the active window, '$step' not sent"; continue }
    [W]::keybd_event([byte][int]$f[1],1,0,[UIntPtr]::Zero); Start-Sleep -Milliseconds 60; [W]::keybd_event([byte][int]$f[1],1,2,[UIntPtr]::Zero); continue }
  if ($k -eq 'key') { $p.Refresh(); $h = $p.MainWindowHandle; $sc = @{27=1;13=28;37=0x14B;38=0x148;39=0x14D;40=0x150;9=15}[[int]$f[1]]
    [W]::PostMessageW($h,0x100,[IntPtr][int]$f[1],[IntPtr](1 + $sc*65536)) | Out-Null; Start-Sleep -Milliseconds 60
    [W]::PostMessageW($h,0x101,[IntPtr][int]$f[1],[IntPtr](3221225473 + $sc*65536)) | Out-Null; continue }
  if ($k -eq 'click') { $p.Refresh(); $h = $p.MainWindowHandle; $r = New-Object W+R; [W]::GetWindowRect($h,[ref]$r) | Out-Null
    $z = ($r.r-$r.l)/1280; $xy = [double[]]$f[1].Split('/'); $l = [IntPtr]([int]($xy[0]*$z) + 65536*[int]($xy[1]*$z))
    foreach ($m in 0x200,0x201,0x202) { [W]::PostMessageW($h,$m,[IntPtr]0,$l) | Out-Null }; continue }
  if ($k -in 'shot','full') {
    $p.Refresh(); $h=$p.MainWindowHandle; $r = New-Object W+R; [W]::GetWindowRect($h,[ref]$r) | Out-Null
    $w=$r.r-$r.l; $hh=$r.b-$r.t; if ($w -le 0) { 'no window'; continue }
    $b = New-Object Drawing.Bitmap $w,$hh; $g=[Drawing.Graphics]::FromImage($b); $dc=$g.GetHdc()
    [W]::PrintWindow($h,$dc,2) | Out-Null; $g.ReleaseHdc($dc); $g.Dispose()
    $sw = if ($k -eq 'full') { $w } else { 960 }; $s = New-Object Drawing.Bitmap $b,([int]$sw),([int]($sw*$hh/$w)); $s.Save("$out\$($f[1]).png"); $s.Dispose(); $b.Dispose()
    "shot $($f[1]) mem=$([int]($p.WorkingSet64/1MB))MB responding=$($p.Responding)"; continue
  }
  $hold = 0.12; if ($k -eq 'stick') { if ($f[2]) { $hold=[double]$f[2] } } elseif ($f[1]) { $hold=[double]$f[1] }
  if ($k -eq 'stick') { Set-Pad 0 ([double[]]$f[1].Split('/')) }
  elseif ($k -eq 'lt') { Set-Pad 0 @(0,0,0,0) 255 0 } elseif ($k -eq 'rt') { Set-Pad 0 @(0,0,0,0) 0 255 }
  elseif ($k -eq 'lt+down') { Set-Pad 2 @(0,0,0,0) 255 0 } elseif ($k -eq 'rt+down') { Set-Pad 2 @(0,0,0,0) 0 255 }
  elseif ($buttons.ContainsKey($k)) { Set-Pad $buttons[$k] } else { "unknown step $step"; continue }
  Start-Sleep -Milliseconds ([int]($hold*1000)); if ($k -eq 'stick' -and "$($Rest[$n+1])".StartsWith('stick')) { continue }; if ($k -match '^[lr]t' -and "$($Rest[$n+1])" -match '^[lr]t') { continue }; Set-Pad; Start-Sleep -Milliseconds 250
}
