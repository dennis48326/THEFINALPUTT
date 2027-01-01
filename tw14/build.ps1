# Build the port. usage: .\build.ps1 [debug|release|relwithdebinfo]
param([string]$Config = 'relwithdebinfo')
$ErrorActionPreference = 'Stop'
$root = $PSScriptRoot
$vs = & "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe" -latest -products * -property installationPath
& "$vs\Common7\Tools\Launch-VsDevShell.ps1" -Arch amd64 -HostArch amd64 -SkipAutomaticLocation | Out-Null
$env:CMAKE_PREFIX_PATH = (Resolve-Path "$root\..\sdk\rexglue-sdk\out\install\win-amd64").Path
Set-Location $root
cmake --preset win-amd64
if ($LASTEXITCODE) { exit $LASTEXITCODE }
cmake --build --preset "win-amd64-$Config" -- -k 0
exit $LASTEXITCODE
