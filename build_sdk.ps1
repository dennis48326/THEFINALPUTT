# Builds and installs the ReXGlue SDK (sdk/rexglue-sdk/out/install/win-amd64).
$ErrorActionPreference = 'Stop'
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath
& "$vs\Common7\Tools\Launch-VsDevShell.ps1" -Arch amd64 -HostArch amd64 -SkipAutomaticLocation | Out-Null
Set-Location $PSScriptRoot\sdk\rexglue-sdk
cmake --preset win-amd64
if ($LASTEXITCODE) { exit $LASTEXITCODE }
foreach ($config in 'RelWithDebInfo', 'Release') {   # rexglue.exe itself only installs with Release
  cmake --build out/build/win-amd64 --target install --config $config
  if ($LASTEXITCODE) { exit $LASTEXITCODE }
}
# The install registers this SDK for every CMake project. Undone, so that other ports keep their own.
$here = $PSScriptRoot.Replace('\', '/')
$key = 'HKCU:\Software\Kitware\CMake\Packages\rexglue'
if (Test-Path $key) {
  $item = Get-Item $key
  foreach ($name in $item.GetValueNames()) {
    if ($item.GetValue($name) -like "$here/*") { Remove-ItemProperty $key $name }
  }
}
exit 0
