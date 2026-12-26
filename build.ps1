param(
    [ValidateSet("Release", "Debug")]
    [string]$Config = "Release"
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $MyInvocation.MyCommand.Path

$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (-not (Test-Path $vswhere)) {
    throw "Visual Studio Installer (vswhere.exe) not found."
}

$vsPath = & $vswhere -latest -requires Microsoft.VisualStudio.Component.VC.Tools.x86.x64 -property installationPath
if (-not $vsPath) {
    throw "Visual Studio with MSVC C++ tools not found."
}

$vcvars = Join-Path $vsPath "VC\Auxiliary\Build\vcvars64.bat"
if (-not (Test-Path $vcvars)) {
    throw "vcvars64.bat not found at $vcvars"
}

$outDir = Join-Path $root "build\$Config"
New-Item -ItemType Directory -Force -Path $outDir | Out-Null

$rcCmd = "rc /nologo /c65001 /fo `"$outDir\app.res`" `"$root\res\app.rc`""

$commonFlags = "/nologo /std:c++20 /utf-8 /W4 /EHsc /DUNICODE /D_UNICODE /DWIN32_LEAN_AND_MEAN /DNOMINMAX /D_WIN32_WINNT=0x0A00 /I`"$root\src`""
if ($Config -eq "Release") {
    $clFlags = "$commonFlags /MT /O1 /Os /GL /Gw /Gy /DNDEBUG"
    $linkFlags = "/NOLOGO /SUBSYSTEM:WINDOWS /MANIFEST:NO /LTCG /OPT:REF /OPT:ICF"
} else {
    $clFlags = "$commonFlags /MTd /Od /Zi /D_DEBUG"
    $linkFlags = "/NOLOGO /SUBSYSTEM:WINDOWS /MANIFEST:NO /DEBUG"
}

$sources = "`"$root\src\main.cpp`" `"$root\src\battery_info.cpp`" `"$root\src\i18n.cpp`" `"$root\src\renderer.cpp`""
$libs = "setupapi.lib powrprof.lib dwmapi.lib user32.lib gdi32.lib advapi32.lib"
$exePath = "$outDir\BatteryInfo.exe"

$clCmd = "cl $clFlags /Fo`"$outDir\\`" $sources /Fe`"$exePath`" `"$outDir\app.res`" /link $linkFlags $libs"

$fullCmd = "`"$vcvars`" >nul && $rcCmd && $clCmd"
Write-Host "Building BatteryInfo ($Config)..."
cmd /c $fullCmd
if ($LASTEXITCODE -ne 0) {
    throw "Build failed with exit code $LASTEXITCODE"
}

$info = Get-Item $exePath
$kb = [math]::Round($info.Length / 1KB, 1)
Write-Host "Build succeeded: $exePath ($kb KB)"
