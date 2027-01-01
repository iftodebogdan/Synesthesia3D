# PowerShell 7 passes on the folders of its own modules, which do not work in Windows PowerShell
$env:PSModulePath = "$PSHOME\Modules"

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
