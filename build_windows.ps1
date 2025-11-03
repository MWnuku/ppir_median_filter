param(
    [ValidateSet('Release','Debug')]
    [string]$Config = 'Release'
)

function Find-CMake {
    try {
        $cmd = Get-Command cmake -ErrorAction Stop
        return $cmd.Source
    } catch {}

    # Try common install path
    $common = 'C:\Program Files\CMake\bin\cmake.exe'
    if (Test-Path $common) { return $common }

    # Try Visual Studio bundled CMake via vswhere
    $vswhere = "$Env:ProgramFiles(x86)\Microsoft Visual Studio\Installer\vswhere.exe"
    if (-not (Test-Path $vswhere)) {
        $vswhere = "$Env:ProgramFiles\Microsoft Visual Studio\Installer\vswhere.exe"
    }
    if (Test-Path $vswhere) {
        $vsInstall = & $vswhere -latest -products * -requires Microsoft.Component.MSBuild -property installationPath 2>$null
        if ($LASTEXITCODE -eq 0 -and $vsInstall) {
            $cand = Join-Path $vsInstall 'Common7/IDE/CommonExtensions/Microsoft/CMake/CMake/bin/cmake.exe'
            if (Test-Path $cand) { return $cand }
        }
    }

    return $null
}

$cmakePath = Find-CMake
if (-not $cmakePath) {
    Write-Host "CMake was not found on PATH or in common locations." -ForegroundColor Yellow
    Write-Host "Try one of the following:" -ForegroundColor Yellow
    Write-Host "  - Install CMake: winget install Kitware.CMake (or choco install cmake)"
    Write-Host "  - Open 'x64 Native Tools Command Prompt for VS' or 'Developer PowerShell for VS'"
    Write-Host "  - After installing, re-run: .\build_windows.ps1"
    exit 1
}

Write-Host "Using CMake: $cmakePath" -ForegroundColor Cyan

# Configure (multi-config generators like Visual Studio do not need CMAKE_BUILD_TYPE)
& $cmakePath -S . -B build
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

# Build
& $cmakePath --build build --config $Config
if ($LASTEXITCODE -ne 0) { exit $LASTEXITCODE }

# Compute exe path
$exe = Join-Path (Resolve-Path 'build').Path 'median.exe'
$exeMulti = Join-Path (Resolve-Path 'build').Path (Join-Path $Config 'median.exe')

if (Test-Path $exeMulti) {
    Write-Host "Built: $exeMulti" -ForegroundColor Green
    Write-Host "Example run: `"$exeMulti`" --selftest"
} elseif (Test-Path $exe) {
    Write-Host "Built: $exe" -ForegroundColor Green
    Write-Host "Example run: `"$exe`" --selftest"
} else {
    Write-Host "Build finished, but median.exe was not found. Check the build output." -ForegroundColor Yellow
}
