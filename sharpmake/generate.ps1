# Runs Sharpmake for one script. The first time, it downloads Sharpmake and vcpkg into the build folder next to the script.
param([Parameter(Mandatory)][string]$Script, [Parameter(ValueFromRemainingArguments)][string[]]$Options)
$ErrorActionPreference = 'Stop'

# PowerShell 7 passes on the folders of its own modules, which do not work in Windows PowerShell
$env:PSModulePath = "$PSHOME\Modules"

$build = Join-Path (Split-Path $Script) 'build'

# vcpkg builds the external libraries in this folder, once for all clones. It is a link if they are kept elsewhere.
$cache = Join-Path $env:LOCALAPPDATA 'vcpkg'
if (-not (Test-Path $cache)) {
    # Nobody can answer on a build machine, or when another program runs this
    if (-not $env:CI -and -not [Console]::IsInputRedirected) {
        Write-Host 'The external libraries need up to 4 GB on this PC, once for all clones.'
        $folder = (Read-Host "Type a folder for them, or press Enter for $cache").Trim('" ')
    }
    if ($folder) {
        $target = (New-Item -ItemType Directory -Force $folder).FullName
        New-Item -ItemType Junction $cache -Target $target | Out-Null
    } else {
        New-Item -ItemType Directory $cache | Out-Null
    }
}

function Save-Download([string]$Url, [string]$Sha256, [string]$File) {
    Write-Host "Downloading $Url"
    New-Item -ItemType Directory -Force (Split-Path $File) | Out-Null
    $ProgressPreference = 'SilentlyContinue' # showing it makes the download many times slower
    [Net.ServicePointManager]::SecurityProtocol = 'Tls12'
    Invoke-WebRequest $Url -OutFile $File -UseBasicParsing
    if ((Get-FileHash $File -Algorithm SHA256).Hash -ne $Sha256) {
        throw "$File is not the expected file."
    }
}

# Both folders only get their final name when they are complete
$sharpmake = Join-Path $build 'sharpmake-1.12.0'
if (-not (Test-Path $sharpmake)) {
    Save-Download 'https://github.com/ubisoft/Sharpmake/releases/download/1.12.0/Sharpmake-net8.0-Windows-1.12.0.zip' `
        'F03D9B474B7C4D373EC983E8B5D4748648FF3844AECB3BFD62D2AB214B68DAF6' "$sharpmake.zip"
    Expand-Archive "$sharpmake.zip" "$sharpmake.new" -Force
    Rename-Item "$sharpmake.new" $sharpmake
    Remove-Item "$sharpmake.zip"
}

# The scripts run vcpkg for the external libraries
$env:VCPKG_ROOT = Join-Path $build 'vcpkg-2026-11-30'
$env:VCPKG_DISABLE_METRICS = 1
if (-not (Test-Path $env:VCPKG_ROOT)) {
    $release = 'https://github.com/microsoft/vcpkg-tool/releases/download/2026-11-30'
    Save-Download "$release/vcpkg.exe" '7C4019759E715731E068FE689B91E3C95C0DD2D3E64DA80300C0E90CC3CA565B' "$env:VCPKG_ROOT.new\vcpkg.exe"
    Save-Download "$release/vcpkg-standalone-bundle.tar.gz" '37CF4EC6B9B671AFED71771DCB1E14E7F8D43E33645D964A3B05AC39F1FAB43D' "$env:VCPKG_ROOT.tar.gz"
    & "$env:SystemRoot\System32\tar.exe" -xzf "$env:VCPKG_ROOT.tar.gz" -C "$env:VCPKG_ROOT.new"
    if ($LASTEXITCODE) { throw "$env:VCPKG_ROOT.tar.gz could not be unpacked." }
    Rename-Item "$env:VCPKG_ROOT.new" $env:VCPKG_ROOT
    Remove-Item "$env:VCPKG_ROOT.tar.gz"
}

# Sharpmake needs .NET 8 or later. Visual Studio has it, whether or not it is installed for everyone.
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (Test-Path $vswhere) {
    $dotnet = & $vswhere -latest -products * -find 'dotnet\net*\runtime\dotnet.exe' | Select-Object -Last 1
    if ($dotnet) { $env:DOTNET_ROOT = Split-Path $dotnet }
}

& "$sharpmake\Sharpmake.Application.exe" "/sources(@'$Script')" @Options
exit $LASTEXITCODE
