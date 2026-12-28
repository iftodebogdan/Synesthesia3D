# Runs Sharpmake for one script. Downloads it the first time, into the build folder next to the script.
param([Parameter(Mandatory)][string]$Script, [Parameter(ValueFromRemainingArguments)][string[]]$Options)
$ErrorActionPreference = 'Stop'

# PowerShell 7 passes on the folders of its own modules, which do not work in Windows PowerShell
$env:PSModulePath = "$PSHOME\Modules"

$version = '1.12.0'
$sha256 = 'F03D9B474B7C4D373EC983E8B5D4748648FF3844AECB3BFD62D2AB214B68DAF6'
$url = "https://github.com/ubisoft/Sharpmake/releases/download/$version/Sharpmake-net8.0-Windows-$version.zip"

$build = Join-Path (Split-Path $Script) 'build'
$folder = Join-Path $build "sharpmake-$version"
if (-not (Test-Path $folder)) {
    Write-Host "Downloading Sharpmake $version"
    New-Item -ItemType Directory -Force $build | Out-Null
    $download = "$folder.zip"
    $ProgressPreference = 'SilentlyContinue' # showing it makes the download many times slower
    [Net.ServicePointManager]::SecurityProtocol = 'Tls12'
    Invoke-WebRequest $url -OutFile $download -UseBasicParsing
    if ((Get-FileHash $download -Algorithm SHA256).Hash -ne $sha256) {
        throw "$download is not the expected file."
    }
    Expand-Archive $download "$folder.new" -Force
    Rename-Item "$folder.new" $folder
    Remove-Item $download
}

# It needs .NET 8 or later. Visual Studio has it, whether or not it is installed for everyone.
$vswhere = "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe"
if (Test-Path $vswhere) {
    $dotnet = & $vswhere -latest -products * -find 'dotnet\net*\runtime\dotnet.exe' | Select-Object -Last 1
    if ($dotnet) { $env:DOTNET_ROOT = Split-Path $dotnet }
}

& "$folder\Sharpmake.Application.exe" "/sources(@'$Script')" @Options
exit $LASTEXITCODE
