# Returns the folder of a software renderer: WARP for Direct3D 11 and 12, or Mesa's driver lavapipe for Vulkan. Downloads it
# if it is missing. Windows has a WARP too, but another version renders slightly different images.
param([Parameter(Mandatory)][ValidateSet('warp', 'lavapipe')][string]$Name, [Parameter(Mandatory)][string]$Folder)
$ErrorActionPreference = 'Stop'
. "$PSScriptRoot\..\sharpmake\download.ps1"

$version = @{ warp = '1.0.23'; lavapipe = '26.3.3' }[$Name]
$target = Join-Path $Folder "$Name-$version"

function Expand-Download([string]$Url, [string]$Sha256, [string]$FolderInside, [string[]]$Files) {
    Save-Download $Url $Sha256 "$target.download"
    New-Item -ItemType Directory -Force "$target.new" | Out-Null
    $depth = $FolderInside.Split('/').Count
    & "$env:SystemRoot\System32\tar.exe" -xf "$target.download" -C "$target.new" --strip-components $depth @($Files | ForEach-Object { "$FolderInside/$_" })
    if ($LASTEXITCODE) { throw "$Url could not be unpacked." }
    Remove-Item "$target.download"
}

if (-not (Test-Path $target)) {
    if ($Name -eq 'warp') {
        Expand-Download "https://api.nuget.org/v3-flatcontainer/microsoft.direct3d.warp/$version/microsoft.direct3d.warp.$version.nupkg" `
            '700769C2BEEEA43561F0A0E4337532FBD712BE37DB8A005AB72F17823F34F3F5' 'build/native/bin/x64' 'd3d10warp.dll'
    } else {
        Expand-Download "https://github.com/pal1000/mesa-dist-win/releases/download/$version/mesa3d-$version-release-msvc.7z" `
            '13E1EAC06EAE95235D9FC539479E76249AAE620073DB2A9F3724C25A4D92F48C' 'x64' 'vulkan_lvp.dll', 'lvp_icd.x86_64.json'

        # Vulkan's loader comes with the driver of a graphics card. Build machines may have one too, but of any version
        if ($env:CI -or -not (Test-Path "$env:SystemRoot\System32\vulkan-1.dll")) {
            Expand-Download 'https://sdk.lunarg.com/sdk/download/1.4.370.0/windows/VulkanRT-X64-1.4.370.0-Components.zip' `
                'C6DA9E9A9CD77302E93FA4D1C5E1BBE7587ABAD80108D5DBEBEBE0D9EE9DD82F' 'VulkanRT-X64-1.4.370.0-Components/x64' 'vulkan-1.dll'
        }
    }
    Rename-Item "$target.new" $target
}

# VK_DRIVER_FILES is the way to choose a driver, but the loader ignores it for administrators, as on GitHub's machines
if ($Name -eq 'lavapipe' -and $env:CI) {
    $drivers = 'HKLM:\SOFTWARE\Khronos\Vulkan\Drivers'
    New-Item $drivers -Force | Out-Null
    New-ItemProperty $drivers -Name "$target\lvp_icd.x86_64.json" -Value 0 -PropertyType DWord -Force | Out-Null
}

$target
