# Prints the sound level a process sends to its output: audio_level.ps1 <pid> [seconds]
param([int]$ProcessId,[double]$Seconds=5)
Add-Type @"
using System; using System.Runtime.InteropServices;
[ComImport,Guid("BCDE0395-E52F-467C-8E3D-C4579291692E")] class MMDE {}
[Guid("A95664D2-9614-4F35-A746-DE8DB63617E6"),InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IMMDE { int a(); [PreserveSig] int GetDefaultAudioEndpoint(int f,int r,out IMMD d); }
[Guid("D666063F-1587-4E43-81F1-B948E807363F"),InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IMMD { [PreserveSig] int Activate(ref Guid i,int c,IntPtr p,[MarshalAs(UnmanagedType.IUnknown)] out object o); }
[Guid("77AA99A0-1BD6-484F-8BC7-2C654C9A9B6F"),InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IASM2 { int a(); int b(); [PreserveSig] int GetSessionEnumerator(out IASE e); }
[Guid("E2F5BB11-0570-40CA-ACDD-3AA01277DEE8"),InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IASE { [PreserveSig] int GetCount(out int n); [PreserveSig] int GetSession(int i,[MarshalAs(UnmanagedType.IUnknown)] out object s); }
[Guid("bfb7ff88-7239-4fc9-8fa2-07c950be9c6d"),InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IASC2 { int a();int b();int c();int d();int e();int f();int g();int h();int i();int j();int k(); [PreserveSig] int GetProcessId(out uint p); }
[Guid("C02216F6-8C67-4B5B-9D00-D008E73E0064"),InterfaceType(ComInterfaceType.InterfaceIsIUnknown)] interface IAMI { [PreserveSig] int GetPeakValue(out float v); }
public static class Audio { public static float Peak(uint pid){ IMMD d; ((IMMDE)new MMDE()).GetDefaultAudioEndpoint(0,1,out d); Guid g=typeof(IASM2).GUID; object o; d.Activate(ref g,23,IntPtr.Zero,out o); IASE e; ((IASM2)o).GetSessionEnumerator(out e); int n; e.GetCount(out n); float best=-1; for(int i=0;i<n;i++){ object s; e.GetSession(i,out s); uint p; ((IASC2)s).GetProcessId(out p); if(p==pid){ float v; ((IAMI)s).GetPeakValue(out v); if(v>best) best=v; } } return best; } }
"@
$v=@(); $end=(Get-Date).AddSeconds($Seconds); while((Get-Date) -lt $end){ $v+=[Audio]::Peak($ProcessId); Start-Sleep -Milliseconds 50 }
"sound level over {0}s: highest {1:n3}, average {2:n3}, silent samples {3} of {4}" -f $Seconds,($v|Measure-Object -Maximum).Maximum,($v|Measure-Object -Average).Average,@($v|Where-Object {$_ -le 0}).Count,$v.Count
