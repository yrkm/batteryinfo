param(
    [ValidateSet("Release", "Debug")]
    [string]$Config = "Release",
    [string]$Version = "1.0.0",
    [switch]$Test
)

$ErrorActionPreference = "Stop"
$root = Split-Path -Parent $MyInvocation.MyCommand.Path

# Normalize version string (e.g. "v1.2.3" -> 1, 2, 3, 0)
$cleanVer = $Version.TrimStart("v", "V")
if ($cleanVer -notmatch '^(\d+)\.(\d+)\.(\d+)(?:\.(\d+))?$') {
    throw "Invalid version format '$Version'. Expected MAJOR.MINOR.PATCH (e.g. 1.0.0 or v1.0.0)."
}
$verMajor = [int]$Matches[1]
$verMinor = [int]$Matches[2]
$verPatch = [int]$Matches[3]
$verBuild = if ($Matches[4]) { [int]$Matches[4] } else { 0 }
$verStr = "$verMajor.$verMinor.$verPatch.$verBuild"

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

# Import MSVC environment variables into current PowerShell process safely (no cmd /c string interpolation for build commands)
$envDump = & cmd.exe /d /c "`"$vcvars`" >nul && set"
if ($LASTEXITCODE -ne 0) {
    throw "Failed to initialize MSVC environment via vcvars64.bat"
}
foreach ($line in $envDump) {
    $idx = $line.IndexOf('=')
    if ($idx -gt 0) {
        $name = $line.Substring(0, $idx)
        $val = $line.Substring($idx + 1)
        [System.Environment]::SetEnvironmentVariable($name, $val, "Process")
    }
}

$outDir = Join-Path $root "build\$Config"
$objDir = Join-Path $outDir "obj"
New-Item -ItemType Directory -Force -Path $objDir | Out-Null

# Generate version-synced manifest in objDir (keeps res/app.manifest clean)
$srcManifest = Get-Content -Raw -Encoding UTF8 (Join-Path $root "res\app.manifest")
$genManifestPath = Join-Path $objDir "app.manifest"
$genManifest = $srcManifest -replace 'version="1\.0\.0\.0"', "version=`"$verStr`""
[System.IO.File]::WriteAllText($genManifestPath, $genManifest, (New-Object System.Text.UTF8Encoding($false)))

$manifestRcPath = $genManifestPath.Replace("\", "\\")
$resFile = Join-Path $objDir "app.res"
$rcArgs = @(
    "/nologo",
    "/c65001",
    "/DAPP_VER_MAJOR=$verMajor",
    "/DAPP_VER_MINOR=$verMinor",
    "/DAPP_VER_PATCH=$verPatch",
    "/DAPP_VER_BUILD=$verBuild",
    "/DAPP_VER_STR=\`"$verStr\`"",
    "/DAPP_MANIFEST_PATH=\`"$manifestRcPath\`"",
    "/fo$resFile",
    (Join-Path $root "res\app.rc")
)

$commonFlags = @(
    "/nologo",
    "/std:c++20",
    "/utf-8",
    "/W4",
    "/WX",
    "/EHsc",
    "/GS",
    "/guard:cf",
    "/DUNICODE",
    "/D_UNICODE",
    "/DWIN32_LEAN_AND_MEAN",
    "/DNOMINMAX",
    "/D_WIN32_WINNT=0x0A00",
    "/I$(Join-Path $root 'src')"
)

if ($Config -eq "Release") {
    $configFlags = @("/MT", "/O1", "/Os", "/GL", "/Gw", "/Gy", "/DNDEBUG")
    $linkFlags = @(
        "/NOLOGO",
        "/SUBSYSTEM:WINDOWS",
        "/MANIFEST:NO",
        "/LTCG",
        "/OPT:REF",
        "/OPT:ICF",
        "/DYNAMICBASE",
        "/HIGHENTROPYVA",
        "/NXCOMPAT",
        "/GUARD:CF",
        "/CETCOMPAT",
        "/DELAYLOAD:setupapi.dll",
        "/DELAYLOAD:powrprof.dll",
        "/DELAYLOAD:dwmapi.dll"
    )
} else {
    $configFlags = @("/MTd", "/Od", "/Zi", "/D_DEBUG")
    $linkFlags = @(
        "/NOLOGO",
        "/SUBSYSTEM:WINDOWS",
        "/MANIFEST:NO",
        "/DEBUG",
        "/DYNAMICBASE",
        "/HIGHENTROPYVA",
        "/NXCOMPAT",
        "/GUARD:CF",
        "/CETCOMPAT",
        "/DELAYLOAD:setupapi.dll",
        "/DELAYLOAD:powrprof.dll",
        "/DELAYLOAD:dwmapi.dll"
    )
}

$sources = @(
    (Join-Path $root "src\main.cpp"),
    (Join-Path $root "src\battery_info.cpp"),
    (Join-Path $root "src\i18n.cpp"),
    (Join-Path $root "src\renderer.cpp")
)
$libs = @("setupapi.lib", "powrprof.lib", "dwmapi.lib", "delayimp.lib", "user32.lib", "gdi32.lib", "advapi32.lib")
$exePath = Join-Path $outDir "BatteryInfo.exe"

Write-Host "Building BatteryInfo ($Config, v$verStr)..."
& rc.exe @rcArgs
if ($LASTEXITCODE -ne 0) {
    throw "Resource compilation failed with exit code $LASTEXITCODE"
}

$clArgs = @() + $commonFlags + $configFlags + @("/Fo$objDir\") + $sources + @("/Fe$exePath", $resFile, "/link") + $linkFlags + $libs
& cl.exe @clArgs
if ($LASTEXITCODE -ne 0) {
    throw "Build failed with exit code $LASTEXITCODE"
}

$info = Get-Item $exePath
$kb = [math]::Round($info.Length / 1KB, 1)
Write-Host "Build succeeded: $exePath ($kb KB)"

if ($Test) {
    $testObjDir = Join-Path $objDir "tests"
    New-Item -ItemType Directory -Force -Path $testObjDir | Out-Null
    $testExe = Join-Path $testObjDir "BatteryInfoTests.exe"
    $testSources = @(
        (Join-Path $root "tests\test_main.cpp"),
        (Join-Path $root "src\battery_info.cpp"),
        (Join-Path $root "src\i18n.cpp")
    )
    $testArgs = @() + $commonFlags + @("/MT", "/O1", "/Fo$testObjDir\") + $testSources + @(
        "/Fe$testExe",
        "/link",
        "/NOLOGO",
        "/SUBSYSTEM:CONSOLE",
        "/DYNAMICBASE",
        "/HIGHENTROPYVA",
        "/NXCOMPAT",
        "/GUARD:CF",
        "setupapi.lib",
        "powrprof.lib",
        "advapi32.lib"
    )

    Write-Host "Building and running unit tests..."
    & cl.exe @testArgs
    if ($LASTEXITCODE -ne 0) {
        throw "Unit test build failed with exit code $LASTEXITCODE"
    }
    & $testExe
    if ($LASTEXITCODE -ne 0) {
        throw "Unit tests failed with exit code $LASTEXITCODE"
    }
}
